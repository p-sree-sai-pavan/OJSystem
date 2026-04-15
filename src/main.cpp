#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include "db/db_connection.h"
#include "db/problems_db.h"
#include "db/submissions_db.h"
#include "cli/menu.h"
#include "cli/problem_view.h"
#include "cli/commands.h"
#include "judge/compiler.h"
#include "judge/judge_engine.h"
#include "judge/queue.h"
#include "judge/hasher.h"

namespace fs = std::filesystem;

static nlohmann::json g_cfg;

static void handle_job(JudgeJob job) {
    auto prob_opt = db_get_problem(job.problem_id);
    if (!prob_opt) return;
    auto& prob = *prob_opt;
    auto  tcs  = db_get_testcases(job.problem_id);

    std::string src_dir = g_cfg["sandbox"]["src_dir"];
    std::string bin_dir = g_cfg["sandbox"]["bin_dir"];

    // copy source to sandbox
    fs::create_directories(src_dir);
    std::string src_path = src_dir + "/" + job.file_hash + ".cpp";
    fs::copy_file(job.file_path, src_path,
                  fs::copy_options::overwrite_existing);

    // compile
    db_update_submission(job.submission_id, "PENDING", 0, "[]", "", "compiling");
    auto cr = compile(src_path, bin_dir);
    if (!cr.success) {
        db_update_submission(job.submission_id, "CE", 0, "[]", cr.ce_output, "done");
        std::cout << "\n[CE] Compilation Error:\n" << cr.ce_output << "\n> ";
        std::cout.flush();
        return;
    }

    // judge
    db_update_submission(job.submission_id, "PENDING", 0, "[]", "", "running");
    std::string sandbox = bin_dir + "/run_" + job.file_hash;
    auto jr = judge(cr.binary_path, prob, tcs, sandbox);

    // build tc_results JSON
    nlohmann::json tc_json = nlohmann::json::array();
    for (auto& r : jr.tc_results) {
        tc_json.push_back({
            {"tc", r.tc_index},
            {"verdict", r.verdict},
            {"runtime_ms", (int)r.runtime_ms},
            {"signal", r.signal_name}
        });
    }

    db_update_submission(job.submission_id, jr.final_verdict,
                         jr.max_runtime_ms, tc_json.dump(), "", "done");

    // print results
    std::cout << "\n=== Judge Results ===\n";
    for (auto& r : jr.tc_results) {
        std::cout << "  TC " << r.tc_index << ": " << r.verdict
                  << "  (" << (int)r.runtime_ms << "ms)";
        if (!r.signal_name.empty())
            std::cout << "  [" << r.signal_name << "]";
        std::cout << "\n";
    }
    std::cout << "Final: " << jr.final_verdict
              << "  max " << (int)jr.max_runtime_ms << "ms\n\n> ";
    std::cout.flush();
}

int main() {
    std::ifstream f("config.json");
    if (!f) { std::cerr << "config.json not found\n"; return 1; }
    g_cfg = nlohmann::json::parse(f);

    try {
        DBConnection::instance().connect(g_cfg["db"]);
    } catch (const std::exception& e) {
        std::cerr << "DB error: " << e.what() << "\n"; return 1;
    }

    int workers = g_cfg["judge"]["worker_threads"].get<int>();
    JudgeQueue q(workers, handle_job);

    int current_problem = -1;
    std::cout << "Online Judge  |  type /help for commands\n";
    show_problem_list();

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;

        if (line == "/exit") break;
        else if (line == "/help") {
            std::cout 
                << "  <number>               open problem by ID\n"
                << "  /submit <filepath>     submit .cpp file\n"
                << "  /submissions [--problem <id>] [--verdict <v>]\n"
                << "  /problems [--tag <tag>]\n"
                << "  /profile\n"
                << "  /exit\n";
        }
        else if (line == "/profile") {
            cmd_profile();
        }
        else if (line.rfind("/submissions", 0) == 0) {
            cmd_submissions(line.substr(12));
        }
        else if (line.rfind("/problems", 0) == 0) {
            auto pos = line.find("--tag ");
            if (pos != std::string::npos)
                show_problem_list_by_tag(line.substr(pos + 6));
            else
                show_problem_list();
        }
        else if (line.rfind("/submit ", 0) == 0) {
            if (current_problem < 0) {
                std::cout << "Open a problem first.\n"; continue;
            }
            std::string path = line.substr(8);
            if (!fs::exists(path)) {
                std::cout << "File not found: " << path << "\n"; continue;
            }
            std::string hash = sha256_file(path);

            // duplicate check
            auto dup = db_find_by_hash(current_problem, hash);
            if (dup) {
                std::cout << "Duplicate submission. Cached verdict: "
                          << dup->verdict << "\n";
                continue;
            }

            int sid = db_insert_submission(current_problem, path, hash);
            std::cout << "Submitted. ID=" << sid << " (judging...)\n";
            q.push({sid, current_problem, path, hash});
        }
        else {
            try {
                int id = std::stoi(line);
                show_problem(id);
                current_problem = id;
            } catch (...) {
                std::cout << "Unknown command. Type /help.\n";
            }
        }
    }
    return 0;
}