#include "commands.h"
#include "../db/submissions_db.h"
#include "../db/db_connection.h"
#include <pqxx/pqxx>
#include <iostream>
#include <iomanip>
#include <sstream>

void cmd_submissions(const std::string& args) {
    int problem_id = -1;
    std::string verdict_filter;

    // parse --problem <id> and --verdict <v>
    std::istringstream ss(args);
    std::string tok;
    while (ss >> tok) {
        if (tok == "--problem") { ss >> problem_id; }
        else if (tok == "--verdict") { ss >> verdict_filter; }
    }

    auto subs = db_get_submissions(problem_id, verdict_filter);
    if (subs.empty()) { std::cout << "No submissions found.\n"; return; }

    std::cout << "\n"
              << std::left
              << std::setw(6)  << "#"
              << std::setw(12) << "Verdict"
              << std::setw(12) << "Runtime"
              << std::setw(10) << "Problem"
              << "Submitted\n"
              << std::string(60, '-') << "\n";

    for (auto& s : subs) {
        std::string rt = s.runtime_ms > 0
                        ? std::to_string((int)s.runtime_ms) + "ms"
                        : "-";
        std::cout << std::left
                  << std::setw(6)  << s.id
                  << std::setw(12) << (s.verdict.empty() ? s.status : s.verdict)
                  << std::setw(12) << rt
                  << std::setw(10) << s.problem_id
                  << s.submitted_at << "\n";
    }
    std::cout << "\n";
}

void cmd_profile() {
    // live queries — no separate profile table needed
    pqxx::work tx(DBConnection::instance().conn());

    auto r1 = tx.exec("SELECT COUNT(DISTINCT problem_id) FROM submissions");
    auto r2 = tx.exec("SELECT COUNT(DISTINCT problem_id) FROM submissions WHERE verdict='AC'");
    auto r3 = tx.exec("SELECT COUNT(*) FROM submissions");
    auto r4 = tx.exec("SELECT COUNT(*) FROM submissions WHERE verdict='AC'");
    auto r5 = tx.exec("SELECT MAX(submitted_at) FROM submissions");

    int attempted  = r1[0][0].as<int>();
    int solved     = r2[0][0].as<int>();
    int total_subs = r3[0][0].as<int>();
    int total_ac   = r4[0][0].as<int>();
    std::string last = r5[0][0].is_null() ? "never" : r5[0][0].as<std::string>();

    double acc = total_subs ? (100.0 * total_ac / total_subs) : 0.0;

    std::cout << "\n=== Profile ===\n"
              << "Problems Attempted : " << attempted  << "\n"
              << "Problems Solved    : " << solved     << "\n"
              << "Total Submissions  : " << total_subs << "\n"
              << "Acceptance Rate    : " << std::fixed << std::setprecision(1) << acc << "%\n"
              << "Last Active        : " << last       << "\n\n";
}