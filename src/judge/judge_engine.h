#pragma once
#include "../db/problems_db.h"
#include "../db/submissions_db.h"
#include <string>
#include <vector>

struct TCResult {
    int         tc_index;
    std::string verdict;   // AC WA TLE MLE RE
    double      runtime_ms;
    std::string signal_name;
};

struct JudgeResult {
    std::string          final_verdict;
    double               max_runtime_ms;
    std::vector<TCResult> tc_results;
};

JudgeResult judge(const std::string& binary,
                  const Problem& problem,
                  const std::vector<TestCase>& test_cases,
                  const std::string& sandbox_dir);