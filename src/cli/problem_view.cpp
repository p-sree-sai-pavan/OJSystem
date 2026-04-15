#include "problem_view.h"
#include "../db/problems_db.h"
#include <iostream>
#include <iomanip>

void show_problem(int id) {
    auto opt = db_get_problem(id);
    if (!opt) { std::cout << "Problem not found.\n"; return; }
    auto& p = *opt;

    std::cout << "\n=== [" << p.id << "] " << p.title << " ===\n";
    std::cout << "Difficulty : " << p.difficulty << "\n";
    std::cout << "Time Limit : " << p.time_limit_ms << " ms\n";
    std::cout << "Memory     : " << p.memory_limit_mb << " MB\n";

    std::string tags;
    for (int i = 0; i < (int)p.tags.size(); i++)
        tags += (i ? ", " : "") + p.tags[i];
    std::cout << "Tags       : " << tags << "\n";
    std::cout << "Accept Rate: " << std::fixed << std::setprecision(1)
              << db_acceptance_rate(id) << "%\n";

    std::cout << "\n--- Description ---\n" << p.description << "\n";

    // visible test cases only
    auto tcs = db_get_testcases(id);
    bool any = false;
    for (auto& tc : tcs) {
        if (tc.is_hidden) continue;
        if (!any) { std::cout << "\n--- Sample Test Cases ---\n"; any = true; }
        std::cout << "\nInput:\n"    << tc.input    << "\n";
        std::cout << "Expected:\n"  << tc.expected  << "\n";
    }
    std::cout << "\n";
}