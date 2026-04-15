#include "menu.h"
#include "../db/problems_db.h"
#include <iostream>
#include <iomanip>

void show_problem_list() {
    auto problems = db_get_all_problems();
    if (problems.empty()) {
        std::cout << "No problems found.\n";
        return;
    }

    std::cout << "\n";
    std::cout << std::left
              << std::setw(6)  << "ID"
              << std::setw(48) << "Title"
              << std::setw(10) << "Difficulty"
              << std::setw(8)  << "Acc%"
              << "Tags\n";
    std::cout << std::string(82, '-') << "\n";

    for (auto& p : problems) {
        double acc = db_acceptance_rate(p.id);
        std::string tags;
        for (int i = 0; i < (int)p.tags.size(); i++)
            tags += (i ? "," : "") + p.tags[i];

        std::cout << std::left
                  << std::setw(6)  << p.id
                  << std::setw(48) << p.title
                  << std::setw(10) << p.difficulty
                  << std::setw(8)  << std::fixed << std::setprecision(1) << acc
                  << tags << "\n";
    }
    std::cout << "\n";
}

void show_problem_list_by_tag(const std::string& tag) {
    auto problems = db_get_all_problems();
    std::cout << "\nProblems tagged '" << tag << "':\n";
    std::cout << std::string(82, '-') << "\n";
    bool found = false;
    for (auto& p : problems) {
        for (auto& t : p.tags) {
            if (t == tag) {
                std::cout << std::left << std::setw(6) << p.id
                          << p.title << "\n";
                found = true;
                break;
            }
        }
    }
    if (!found) std::cout << "No problems found.\n";
    std::cout << "\n";
}