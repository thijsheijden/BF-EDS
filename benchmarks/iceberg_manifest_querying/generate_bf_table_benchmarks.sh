if [ "$1" == "" ]; then
  echo "Missing arguments"
  exit 1
fi

rm benchmark/"$1"_"$2"/*
python generate_benchmarks.py --template_path /Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/benchmarks/iceberg_manifest_querying/load_iceberg_table_bf.benchmark.in -t "$1" -s 8987329487 -m "$2" --bf_encryption_method "$3" -c "$4"
