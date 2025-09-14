# What this script should do:
# 1. Take in some configuration which determines what benchmarks should be run
# 2. Run each of the benchmarks and redirect output to some temporary file
# 3. Parse the output file and calculate requested column averages
# 4. Store results in DuckDB

import argparse
import os
import subprocess
import json
import re
from os import remove
import duckdb
import pandas as pd


stdout = subprocess.DEVNULL


def load_config(configfile_name):
    with open(configfile_name) as configFile:
        config = json.load(configFile)
        configFile.close()
        return config

def calculate_csv_column_metrics(column_name):
    df = pd.read_csv("out.csv")
    col = df[column_name]
    return {"average": col.mean().item(), "median": col.median().item(), "max": col.max().item(), "min": col.min().item()}

def remove_statistics_rows_from_csv():
    subprocess.call("ghead -n -4 out.csv > temp && mv temp out.csv", shell=True)

def run_benchmark(benchmark_name, benchmark_template_args, columns_to_calculate_metrics_for, repetitions):
    global stdout

    # Check if a wildcard was given for the template arguments
    all_benchmark_templates = benchmark_template_args
    if len(benchmark_template_args) == 0 or benchmark_template_args[0] == "*":
        # Load all possible benchmarks
        all_benchmark_templates.clear()
        temp = os.popen(f"../cmake-build-release/benchmarks/bench_BF_EDS_NC --benchmark_filter={benchmark_name}* --benchmark_list_tests").read().split('\n')
        temp = temp[:-1]
        for template in temp:
            # Grab just the template argument
            match = re.search(r"<(.*?)>", template)
            if match and not match.group(1) in all_benchmark_templates:
                all_benchmark_templates.append(f"{benchmark_name}<{match.group(1)}>")
            else:
                all_benchmark_templates.append(template)

    # Run each templated benchmark
    results = []
    for benchmark_template in all_benchmark_templates:
        # Run the benchmark
        print(f"Running benchmark {benchmark_name} with template <{benchmark_template}>...")
        cmd = f"../cmake-build-release/benchmarks/bench_BF_EDS_NC --benchmark_format=csv --benchmark_out_format=csv --benchmark_repetitions={repetitions} --benchmark_filter='{benchmark_template}' > out.csv"
        subprocess.call(cmd, shell=True, stdout=stdout, stderr=stdout)

        # Convert the benchmark template string to a dictionary specifying the templates
        template_vars = {}
        idx = 0
        for t in benchmark_template.split(','):
            template_vars[f"t{idx}"] = t
            idx += 1

        # Remove the last four lines of the CSV file if repetitions > 1 as these rows contain aggregates which mess up our own statistics
        remove_statistics_rows_from_csv()

        # For each of the requested columns, calculate metrics
        column_metrics = []
        for column_name in columns_to_calculate_metrics_for:
            column_metrics.append({column_name: calculate_csv_column_metrics(column_name)})
        results.append({"template": template_vars, "metrics": column_metrics})

    return results

def write_results_to_duckdb(benchmark_name, benchmark_run_description, results):
    with duckdb.connect("benchmark_results.db") as con:
        # Create table for this benchmark, if no table exists yet
        con.sql(f'CREATE TABLE IF NOT EXISTS {benchmark_name} (timestamp TIMESTAMP, run_description STRING, template_vars JSON, result_metrics JSON)')

        for template in results[benchmark_name]:
            con.sql(f"INSERT INTO {benchmark_name} VALUES (current_timestamp, '{benchmark_run_description}', {template['template']}, {template['metrics']})")

        # Show the rows in the table we just inserted
        con.sql(f'SELECT * FROM {benchmark_name} ORDER BY timestamp DESC LIMIT {len(results[benchmark_name])}').show()

def main():
    global stdout

    parser = argparse.ArgumentParser(prog="run_benchmark", description="Runs benchmarks using the provided configuration")
    parser.add_argument('-c', '--config', required=True)
    parser.add_argument('-v', '--verbose', action='store_true')
    parser.add_argument('--store', action='store_true')
    parser.add_argument('--description')
    args = parser.parse_args()

    if args.verbose:
        stdout = None

    if args.description != "":
        print(f'Running benchmark with description: {args.description}')

    # Compile the benchmarking binary
    print("Compiling benchmarks binary...")
    subprocess.call("cmake --build ../cmake-build-release --target bench_BF_EDS_NC -j 8", shell=True, stdout=stdout)

    # Load the benchmarking configuration
    config = load_config(args.config)
    repetitions = 5
    if "repetitions" in config:
        repetitions = config["repetitions"]
    print(f"Running for {repetitions} repetitions")

    results = {}
    for benchmark in config["benchmarks_to_run"]:
        results[benchmark] = run_benchmark(benchmark, config["template_arguments"][benchmark], config["columns_to_calculate_metrics_for"][benchmark], repetitions)

        if args.store:
            write_results_to_duckdb(benchmark, args.description, results)
        else:
            with open("benchmark_output.json", "w") as output_file:
                json.dump(results, output_file, ensure_ascii=False, indent=4)

    # Clean up by removing files
    # remove("out.csv")
    # remove("real")

main()