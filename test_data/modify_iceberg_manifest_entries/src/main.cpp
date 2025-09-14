#include <iostream>
#include "fstream"

#include "BF_EDS_NC/include/query_manager.hpp"
#include "BF_EDS_NC/include/private/seeding/keys.hpp"
#include "BF_EDS_NC/include/bloom_filter/256_bit_blocked_bloom_filter.hpp"
#include "BF_EDS_NC/include/bloom_filter/split_block_bloom_filter_no_multiply_shift_hash.hpp"

#include <avro/DataFile.hh>
#include "avro/ValidSchema.hh"
#include "avro/Compiler.hh"
#include "include/manifest_entry_avro.hpp"

// Forward declarations
void castBoundsValueToInt64(uint64_t* dst, const std::vector<uint8_t>& bounds_value_vec);

// Keys used by the query manager
std::string k1 = "4C304578746D6A506C70736D6D554442706174465944664E6942653936685843674E35374A39666B3438776356703533687A5A6F6F456736317030516A4D485A";
std::string k2 = "45656A343332674C466F3879303958315342635841347A6757647869507645384E5A656C58375752463861366C596A6673715A55486950695759417855644856";
std::string aes_key = "e44ce562fdef0ac2a31d082582c4c45fe93197b756fe3671722d51081ca3c51e";

int main(int argc, char** argv) {
    // Check that a directory was given as first argument
    if (argc < 3) {
        fprintf(stderr, "Program requires three arguments: manifest file path, bloom filter m and 'encrypt bloom filters'.\n");
        exit(1);
    }

    // Load Avro output schema
    std::ifstream in("/Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/test_data/iceberg/manifest_entry_avro_schema.json");
    avro::ValidSchema schema;
    std::string schema_error;
    auto e = avro::compileJsonSchema(in, schema, schema_error);
    if (!e) printf("%s\n", schema_error.c_str());

    // Instantiate QueryManager with two of the pre-generated keys
    BF_EDS_NC::QueryManager qm(ULLONG_MAX-1);
    qm.LoadKeys(k1, k2);
    qm.SetBloomFilterSettings(atoi(argv[2]), 8, hash_functions::Highwayhash);

    // Using AES encryption for bloom filters
    BF_EDS_NC::BF_ENCRYPTION_METHOD bf_encryption_method = BF_EDS_NC::NONE;
    auto encryption_method_s = std::string(argv[3]);
    if (encryption_method_s == "aes") {
        bf_encryption_method = BF_EDS_NC::AES;
        qm.LoadAESKey(aes_key);
    } else if (encryption_method_s == "xor") {
        bf_encryption_method = BF_EDS_NC::XOR;
    }
    fprintf(stdout, "Using encryption method %u for bloom filters\n", bf_encryption_method);

    // Read Avro file at given location
    std::vector<manifest_entry> entries;
    try {
        // Parse file
        avro::DataFileReader<manifest_entry> reader(argv[1]);
        manifest_entry entry;
        while (reader.read(entry)) {
            // Get upper and lower bounds arrays
            auto upper_bounds = entry.data_file.upper_bounds.get_array();
            auto lower_bounds = entry.data_file.lower_bounds.get_array();
            auto col_count = upper_bounds.size();

            std::map<int32_t, binary_interval_trees::range<uint64_t>> col_bound_ranges{};
            for (int i = 0; i < col_count; ++i) {
                // TODO: Add 'support' for uint64_t ranges, even though Iceberg does not appear to natively support these
                // Create empty range
                binary_interval_trees::range<uint64_t> r{0, 0};

                // Cast upper and lower bounds to int64 values, depending on the number of bytes in the value vectors
                castBoundsValueToInt64(&r.min, lower_bounds[i].value);
                castBoundsValueToInt64(&r.max, upper_bounds[i].value);

                // Convert the int64_t range to uint64_t range and push to the back of the results vector
                col_bound_ranges[lower_bounds[i].key] = r;
            }

            // For each of the column ranges generate an EBF and add to the bloom_filters manifest entry
            // TODO: Find a unique identifier for each of the files/manifest file entries to use as 'block ID'
            // - UUID in the Parquet file name?
            // - Manifest entry file can't be used as multiple data files might be added in the same manifest file
            // - For now use 0
            std::vector<k144_v145> bloom_filter_entries{};
            for (auto [col_idx, bounds] : col_bound_ranges) {
                k144_v145 bloom_filter_entry{};

                // Create EBF for column range and cast to blocked Parquet bloom filter
    //            auto EBF = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, col_bounds_ranges[idx], bf_encryption_method);
    //            auto blocked_EBF = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(EBF.get());
                auto EBF = qm.CreateEBF<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(0, bounds, bf_encryption_method);
                auto blocked_EBF = reinterpret_cast<bloom_filters::SplitBlockBloomFilterNoMultiplyShiftHash*>(EBF.get());

                // Copy to bloom filter entry struct as pure bytes
                bloom_filter_entry.value.resize(blocked_EBF->blocks.size() * sizeof(uint32x4x2_t));
                memcpy(bloom_filter_entry.value.data(), blocked_EBF->blocks.data(), bloom_filter_entry.value.size());

                // Set key
                bloom_filter_entry.key = col_idx;
                bloom_filter_entries.push_back(bloom_filter_entry);
            }
            entry.data_file.bloom_filters.set_array(bloom_filter_entries);

            // Set upper and lower bounds to null to prevent leakage
            entry.data_file.lower_bounds.set_null();
            entry.data_file.upper_bounds.set_null();

            entries.push_back(entry);
        }

        reader.close();
    } catch (const std::exception& ee) {
        fprintf(stderr, "%s\n", ee.what());
        exit(1);
    }

    // Write to new file
    std::string output_file = std::string(argv[1]);
    avro::DataFileWriter<manifest_entry> writer(output_file.c_str(), schema);
    for (const auto& e : entries) {
        writer.write(e);
    }
    writer.close();
}

void castBoundsValueToInt64(uint64_t* dst, const std::vector<uint8_t>& bounds_value_vec) {
    // TODO: This does not work for strings, we need to either parse the schema to get the column data types, hardcode or
    // use arguments to determine type
    auto n_bytes = bounds_value_vec.size();
    if (n_bytes == 4) {
        memcpy(dst, bounds_value_vec.data(), 4);
    } else if (n_bytes == 8) {
        memcpy(dst, bounds_value_vec.data(), 8);
    }
}