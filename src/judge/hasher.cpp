#include "hasher.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <openssl/sha.h>

std::string sha256_file(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string data = ss.str();

    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(data.c_str()),
           data.size(), hash);

    std::ostringstream hex;
    for (auto b : hash)
        hex << std::hex << std::setw(2) << std::setfill('0') << (int)b;
    return hex.str();
}