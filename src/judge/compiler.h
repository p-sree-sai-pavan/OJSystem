#pragma once
#include <string>

struct CompileResult {
    bool success;
    std::string ce_output;
    std::string binary_path;
};

CompileResult compile(const std::string& src_path, const std::string& bin_dir);