/**
* This file contains methods related to generating and loading keys k1 and k2
*/

#include "openssl/rand.h"
#include "sstream"
#include "iomanip"

#include "query_manager.hpp"

namespace BF_EDS_NC {
    // generateKey generates a key with the specified number of bits (needs to be at least 8).
    key generateKey(size_t numBytes) {
        key k = {std::unique_ptr<uint8_t[]>(new uint8_t[numBytes]), numBytes};
        if(RAND_bytes(k.k.get(), numBytes) != 1) {
            std::cerr << "something went wrong with RAND_bytes" << std::endl;
            exit(1);
        };

        return k;
    };

    std::string exportKeyAsHex(key& k) {
        std::ostringstream oss;
        oss << std::setfill('0');

        for ( int i = 0; i < k.len; i++ )
        {
            oss << std::setw(2) << std::hex << static_cast<int>(k.k[i]);
        }

        return oss.str();
    }

    key hexStringToKey(std::string& hexKey) {
        // Prepend 0 if key is odd-length
        if (hexKey.length() % 2 != 0) hexKey.insert(0, 1, '0');
        uint byteCount = hexKey.length()/2;

        // Create key
        key k = {std::unique_ptr<uint8_t[]>(new uint8_t[byteCount]), byteCount};

        // Convert each 2 char hex pair to byte
        int keyIdx = 0;
        for (uint i = 0; i < hexKey.length(); i += 2) {
            std::string byteSubString = hexKey.substr(i, 2); // Select two chars as hex byte representation
            uint8_t byte = (uint8_t) strtol(byteSubString.c_str(), NULL, 16); // Convert two char substring to byte using hex base 16
            k.k[keyIdx] = byte;
            keyIdx++;
        }

        return k;
    }

    QueryManager& QueryManager::GenerateKeys(size_t numBytes) {
        this->k1 = generateKey(numBytes);
        this->k2 = generateKey(numBytes);
        return *this;
    }

    QueryManager& QueryManager::LoadKeys(std::string &_k1, std::string &_k2) {
        this->k1 = hexStringToKey(_k1);
        this->k2 = hexStringToKey(_k2);
        return *this;
    }

    QueryManager& QueryManager::LoadAESKey(std::string &_k) {
        this->aes_key = hexStringToKey(_k);
        return *this;
    }
}