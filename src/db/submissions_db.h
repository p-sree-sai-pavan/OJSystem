#pragma once
#include <string>
#include <vector>
#include <optional> 

struct Submission {
    int id;
    int problem_id;
    std::string file_hash;
    std::string verdict;
    double runtime_ms;
    std::string tc_results_json;
    std::string ce_output;
    std::string status;
    std::string submitted_at;
};

// Insert new submission, returns its id
int  db_insert_submission(int problem_id, const std::string& file_path,
                          const std::string& file_hash);

// Update after judging
void db_update_submission(int id, const std::string& verdict,
                          double runtime_ms,
                          const std::string& tc_results_json,
                          const std::string& ce_output,
                          const std::string& status);

// Check duplicate by hash+problem
std::optional<Submission> db_find_by_hash(int problem_id, const std::string& hash);

// History queries
std::vector<Submission> db_get_submissions(int problem_id = -1,
                                           const std::string& verdict_filter = "");