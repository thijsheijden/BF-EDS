if [ "$1" == "" ]; then
  echo "Missing arguments"
  exit 1
fi

rm "$1"/*
python generate_benchmarks.py --template_path /Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/benchmarks/iceberg_manifest_querying/load_iceberg_table_ORE_BLK.benchmark.in -t "$1" -s 8987329487 -c "$2"
