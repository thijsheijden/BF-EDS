// Need to run benchmark for a number of file sizes
#include "benchmark/benchmark.h"
#include "openssl/rand.h"
#include "openssl/aes.h"
#include "fstream"
#include "iostream"

bool encrypt_file_gcm(const std::string& input_path,
                      const std::string& output_path,
                      const unsigned char* key,    // 32 bytes
                      const unsigned char* iv,     // 12 bytes recommended for GCM
                      unsigned char* tag);          // 16 bytes output

bool decrypt_file_gcm(const std::string& input_path,
                      const std::string& output_path,
                      const unsigned char* key,    // 32 bytes
                      const unsigned char* iv,     // 12 bytes
                      const unsigned char* tag);    // 16 bytes

void delete_encrypted_files();

std::string parquet_files_dir = "../../benchmarks/parquet_encrypt_decrypt/parquet_files/";
std::vector<std::string> filenames = {"1MB.parquet", "50MB.parquet", "100MB.parquet", "500MB.parquet", "1GB.parquet"};

template<int filename_idx> void BM_Encryption_EncryptParquetFileUsingAES256(benchmark::State& state) {
    // Delete all previously generated encrypted files and create new empty dir
    delete_encrypted_files();

    // Generate random key and IV
    unsigned char key[32];
    unsigned char iv[12];
    unsigned char tag[16];
    RAND_bytes(key, sizeof(key));
    RAND_bytes(iv, sizeof(iv));

    for (auto _ : state) {
        if (!encrypt_file_gcm(parquet_files_dir + filenames[filename_idx], parquet_files_dir + "encrypted/" + filenames[filename_idx] + ".enc", key, iv, tag)) {
            printf("Failed to encrypt file!\n");
        }
    }
}
BENCHMARK(BM_Encryption_EncryptParquetFileUsingAES256<0>);
BENCHMARK(BM_Encryption_EncryptParquetFileUsingAES256<1>);
BENCHMARK(BM_Encryption_EncryptParquetFileUsingAES256<2>);
BENCHMARK(BM_Encryption_EncryptParquetFileUsingAES256<3>);
BENCHMARK(BM_Encryption_EncryptParquetFileUsingAES256<4>);

template<int filename_idx> void BM_Encryption_DecryptParquetFileUsingAES256(benchmark::State& state) {
    // Delete temporary encrypted files directory
    delete_encrypted_files();

    // Generate random key and IV
    unsigned char key[32];
    unsigned char iv[12];
    unsigned char tag[16];
    RAND_bytes(key, sizeof(key));
    RAND_bytes(iv, sizeof(iv));

    // Encrypt the file
    if (!encrypt_file_gcm(parquet_files_dir + filenames[filename_idx], parquet_files_dir + "encrypted/" + filenames[filename_idx] + ".enc", key, iv, tag)) {
        printf("Failed to encrypt file!\n");
    }

    for (auto _ : state) {
        if (!decrypt_file_gcm(parquet_files_dir + "encrypted/" + filenames[filename_idx] + ".enc", parquet_files_dir + "encrypted/" + filenames[filename_idx], key, iv, tag)) {
            printf("Failed to decrypt file!\n");
        }
    }
}
BENCHMARK(BM_Encryption_DecryptParquetFileUsingAES256<0>);
BENCHMARK(BM_Encryption_DecryptParquetFileUsingAES256<1>);
BENCHMARK(BM_Encryption_DecryptParquetFileUsingAES256<2>);
BENCHMARK(BM_Encryption_DecryptParquetFileUsingAES256<3>);
BENCHMARK(BM_Encryption_DecryptParquetFileUsingAES256<4>);

bool encrypt_file_gcm(const std::string& input_path,
                      const std::string& output_path,
                      const unsigned char* key,    // 32 bytes
                      const unsigned char* iv,     // 12 bytes recommended for GCM
                      unsigned char* tag)          // 16 bytes output
{
    const size_t buffer_size = 16384;
    std::vector<unsigned char> in_buffer(buffer_size);
    std::vector<unsigned char> out_buffer(buffer_size + EVP_MAX_BLOCK_LENGTH);

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx)
        return false;

    std::ifstream infile(input_path, std::ios::binary);
    std::ofstream outfile(output_path, std::ios::binary);

    if (!infile || !outfile) {
        EVP_CIPHER_CTX_free(ctx);
        return false;
    }

    if (1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr)) {
        EVP_CIPHER_CTX_free(ctx);
        return false;
    }

    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, nullptr);
    EVP_EncryptInit_ex(ctx, nullptr, nullptr, key, iv);

    int out_len;

    while (infile.good()) {
        infile.read(reinterpret_cast<char*>(in_buffer.data()), buffer_size);
        std::streamsize read_bytes = infile.gcount();

        if (read_bytes <= 0)
            break;

        if (1 != EVP_EncryptUpdate(ctx, out_buffer.data(), &out_len, in_buffer.data(), static_cast<int>(read_bytes))) {
            EVP_CIPHER_CTX_free(ctx);
            return false;
        }

        outfile.write(reinterpret_cast<char*>(out_buffer.data()), out_len);
    }

    if (1 != EVP_EncryptFinal_ex(ctx, out_buffer.data(), &out_len)) {
        EVP_CIPHER_CTX_free(ctx);
        return false;
    }

    outfile.write(reinterpret_cast<char*>(out_buffer.data()), out_len);

    // Get the GCM authentication tag
    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16, tag);

    EVP_CIPHER_CTX_free(ctx);
    return true;
}


bool decrypt_file_gcm(const std::string& input_path,
                      const std::string& output_path,
                      const unsigned char* key,    // 32 bytes
                      const unsigned char* iv,     // 12 bytes
                      const unsigned char* tag)    // 16 bytes
{
    const size_t buffer_size = 16384;
    std::vector<unsigned char> in_buffer(buffer_size);
    std::vector<unsigned char> out_buffer(buffer_size + EVP_MAX_BLOCK_LENGTH);

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx)
        return false;

    std::ifstream infile(input_path, std::ios::binary);
    std::ofstream outfile(output_path, std::ios::binary);

    if (!infile || !outfile) {
        EVP_CIPHER_CTX_free(ctx);
        return false;
    }

    if (1 != EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr)) {
        EVP_CIPHER_CTX_free(ctx);
        return false;
    }

    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, nullptr);
    EVP_DecryptInit_ex(ctx, nullptr, nullptr, key, iv);

    int out_len;

    while (infile.good()) {
        infile.read(reinterpret_cast<char*>(in_buffer.data()), buffer_size);
        std::streamsize read_bytes = infile.gcount();

        if (read_bytes <= 0)
            break;

        if (1 != EVP_DecryptUpdate(ctx, out_buffer.data(), &out_len, in_buffer.data(), static_cast<int>(read_bytes))) {
            EVP_CIPHER_CTX_free(ctx);
            return false;
        }

        outfile.write(reinterpret_cast<char*>(out_buffer.data()), out_len);
    }

    // Set the expected GCM tag before finalization
    EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, const_cast<unsigned char*>(tag));

    if (1 != EVP_DecryptFinal_ex(ctx, out_buffer.data(), &out_len)) {
        EVP_CIPHER_CTX_free(ctx);
        std::cerr << "Decryption failed: authentication tag mismatch\n";
        return false;
    }

    outfile.write(reinterpret_cast<char*>(out_buffer.data()), out_len);

    EVP_CIPHER_CTX_free(ctx);
    return true;
}


void delete_encrypted_files() {
    std::filesystem::remove_all(parquet_files_dir + "encrypted");
    std::filesystem::create_directory(parquet_files_dir + "encrypted");
}