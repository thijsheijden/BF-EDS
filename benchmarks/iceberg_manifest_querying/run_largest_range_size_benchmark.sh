# Set to absolute path to Iceberg repository
ICEBERG_REPOSITORY_PATH=/Users/thijsheijden/Developer/university/Thesis/code/duckdb-iceberg
BASE_CMD="$ICEBERG_REPOSITORY_PATH/build/release/benchmark/benchmark_runner --root-dir ."

bench_out_dir=benchmark_out/compare
if [ ! -d "$bench_out_dir" ]; then
  # Create directory
  mkdir "$bench_out_dir"
fi

${BASE_CMD} --out="$bench_out_dir"/regular_iceberg.out benchmark/ordered_1000000_batch_1000/64.benchmark
${BASE_CMD} --out="$bench_out_dir"/bf_eds.out benchmark/ordered_1000000_batch_1000_bf_aes_16384/64.benchmark
