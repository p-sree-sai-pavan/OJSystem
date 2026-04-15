#pragma once
#include <vector>
#include <string>
#include <optional>

struct Problem {
    int id;
    std::string title;
    std::string description;
    std::string difficulty;
    int time_limit_ms;
    int memory_limit_mb;
    std::vector<std::string> tags;
    std::string checker_path;
    bool use_float_eps;
    double float_epsilon;
};

struct TestCase {
    int id;
    int problem_id;
    std::string input;
    std::string expected;
    bool is_hidden;
    int tc_order;
};

std::vector<Problem>  db_get_all_problems();
std::optional<Problem> db_get_problem(int id);
std::vector<TestCase> db_get_testcases(int problem_id);
double db_acceptance_rate(int problem_id);   // live computed