# This benchmark evaluates the time required to add Bloom filters and ORE ciphertexts to existing Iceberg manifest files

function benchmark_bloom_filters() {
  m=$1

  # Bloom filters benchmark
  # Copy over unaltered manifest files from 'regular_files' directory
  cp regular_files/*.avro bloom_filters/

  # Add Bloom filters to each of the manifest files and time each run
  for manifest_file in bloom_filters/*.avro; do
    time bins/modify_iceberg_manifest_entries_bloom_filters "$manifest_file" "$m" aes
  done
}

benchmark_bloom_filters 16384
benchmark_bloom_filters 32768
benchmark_bloom_filters 65536

# ORE benchmark
# Copy over unaltered manifest files from 'regular_files' directory
cp regular_files/*.avro ORE/

# Add ORE ciphertexts to each of the manifest files and time each run
for manifest_file in ORE/*.avro; do
  time bins/modify_iceberg_manifest_entries_ORE "$manifest_file"
done
