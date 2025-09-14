# This script runs the tests using the duckdb unittest runner and then calculates the test result accuracy
file_count=$1 # e.g. ordered_100000_bf_none
encryption_method=$2
dataset_name=$3
bloom_filter_m=$4
compare_with_non_bf_results=$5

test_dir=/Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/tests/iceberg
test_filter=test/"$file_count"_"$bloom_filter_m"/"$encryption_method"
result_dir=../../test_data/results/accuracy

function run_tests() {
  # Run the unit tests for the given table size (and with or without bloom filters)
  unit_test_runner=/Users/thijsheijden/Developer/university/Thesis/code/duckdb-iceberg/build/release/test/unittest
  $unit_test_runner --test-dir "$test_dir" "$test_filter/*"
}

# Clear results from previous test runs
ran_tests_again=0
if find "$result_dir"/"$file_count"_"$bloom_filter_m"/"$encryption_method" -maxdepth 1 -type f -name 'res_*' | grep -q .; then
	echo "Previous test results available, delete and run tests again? (y/n)"
	read -n1 run_test_again
	if [ "$run_test_again" == 'y' ]; then
    run_tests
    ran_tests_again=1
  fi
else
  run_tests
fi

function calculate_accuracy() {
    accuracy_script_path=../../test_data/results/accuracy/calculate_accuracy.py

    if [ "$compare_with_non_bf_results" != "" ]; then
	    python "$accuracy_script_path" --parquet_files_dir /Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/test_data/datasets/numerical_parquet/"$dataset_name" --result_dir "$result_dir"/"$file_count"_"$bloom_filter_m"/"$encryption_method" --test_range_mapping "$test_dir"/"$test_filter"/test_ranges.json --encryption_method "$encryption_method" --compare_with_non_bf_results -m "$bloom_filter_m"
    else
	    python "$accuracy_script_path" --parquet_files_dir /Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/test_data/datasets/numerical_parquet/"$dataset_name" --result_dir "$result_dir"/"$file_count"_"$bloom_filter_m"/"$encryption_method" --test_range_mapping "$test_dir"/"$test_filter"/test_ranges.json --encryption_method "$encryption_method" -m "$bloom_filter_m"
    fi
}

# Calculate test accuracy
if [ -f "$result_dir"/results_data/"$dataset_name"_"$encryption_method"_"$bloom_filter_m".json ] && [ $ran_tests_again == 0 ]; then
  echo "Existing result file was found, calculate results again?"
	read -n1 calculate_statistics_again
	if [ "$calculate_statistics_again" == 'y' ]; then
	  calculate_accuracy
  fi
else
	  calculate_accuracy
fi

# Generate plots
cd "$result_dir"/results_data
echo "Generating plots"
python generate_plots.py -f "$dataset_name"_"$encryption_method"_"$bloom_filter_m".json
