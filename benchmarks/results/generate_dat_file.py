import csv
import json
import os
import sys
import subprocess

dat_file_rows = {}  # Key: benchmark name, value: results

directories = {
    "calculateCoverageSetWithIncreasingTreeSize": "results/binary_interval_trees/coverage_set/",
    "calculateMinimumCoverageSetWithIncreasingRangeSize": "results/binary_interval_trees/minimum_coverage_set/",
    "calculateMinimumCoverageSetWithIncreasingTreeSize": "results/binary_interval_trees/minimum_coverage_set/",
    "leafNodesAtEndOfPath": "results/binary_interval_trees/leaf_nodes_end_path/",
    "InsertWithIncreasingK": "results/bloom_filters/insert_increasing_k/",
    "InsertWithIncreasingKeySize": "results/bloom_filters/insert_increasing_key_size/",
    "EncryptBloomFilter": "results/lib/encrypt_bloom_filter/",
}


benchmarks_run = []  # Names of all benchmarks that were run

fname = sys.argv[1]
fname_without_dir = fname.split('/')[-1]


def generate_dat():
    with open(fname) as f:
        d = json.load(f)
        data_to_write = False
        benchmark_name = ""
        prev_benchmark_name = ""
        for benchmark in d["benchmarks"]:
            prev_benchmark_name = benchmark_name
            benchmark_name = ((benchmark["run_name"].split('_')[2]).split('/')[0]).split('<')[0]
            if benchmark_name in dat_file_rows:  # We have seen this benchmark before
                # Add data rows
                if len(benchmark["run_name"].split('/')) > 1:
                    data_to_write = True
                    dat_file_row = [benchmark["run_name"].split('/')[1], benchmark["cpu_time"]]
                    dat_file_rows[benchmark_name].append(dat_file_row)
                else:
                    if data_to_write:
                        with open(directories[prev_benchmark_name] + fname_without_dir.split('.')[0] + ".dat", "w") as output_file:
                            csv.writer(output_file, delimiter=' ').writerows(dat_file_rows[prev_benchmark_name])
                            print(f"Wrote results for benchmark {prev_benchmark_name}")
                            data_to_write = False
                        benchmarks_run.append(prev_benchmark_name)
            else:
                dat_file_rows[benchmark_name] = [["#", d['context']['description']], ["#", d['context']['SHA']]]
                dat_file_rows[benchmark_name].append([benchmark["run_name"].split('/')[1], benchmark["cpu_time"]])


def generate_plots():
    for benchmark_name in benchmarks_run:
        filename = directories[benchmark_name] + fname_without_dir.split('.')[0] + ".dat"
        imagename = directories[benchmark_name] + fname_without_dir.split('.')[0] + ".png"
        subprocess.run(["gnuplot", "-c", f"{directories[benchmark_name]}line_chart.plt", filename, imagename])


generate_dat()
# generate_plots()
