#pragma once
#include <string>

enum class CompareMode { STRICT, FLOAT_EPS, CUSTOM };

struct CompareConfig {
    CompareMode mode      = CompareMode::STRICT;
    double      epsilon   = 1e-6;
    std::string checker_path;   // for CUSTOM mode
};

// Returns true if output matches expected
bool compare_output(const std::string& input_file,
                    const std::string& expected_file,
                    const std::string& user_output_file,
                    const CompareConfig& cfg);