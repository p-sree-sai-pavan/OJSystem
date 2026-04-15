#include "submissions_db.h"
#include "db_connection.h"
#include <pqxx/pqxx>
#include <optional>

static Submission row_to_sub(const pqxx::row& r) {
    Submission s;
    s.id               = r["id"].as<int>();
    s.problem_id       = r["problem_id"].as<int>();
    s.file_hash        = r["file_hash"].is_null()      ? "" : r["file_hash"].as<std::string>();
    s.verdict          = r["verdict"].is_null()        ? "" : r["verdict"].as<std::string>();
    s.runtime_ms       = r["runtime_ms"].is_null()     ? 0  : r["runtime_ms"].as<double>();
    s.tc_results_json  = r["tc_results"].is_null()     ? "" : r["tc_results"].as<std::string>();
    s.ce_output        = r["ce_output"].is_null()      ? "" : r["ce_output"].as<std::string>();
    s.status           = r["status"].as<std::string>();
    s.submitted_at     = r["submitted_at"].as<std::string>();
    return s;
}

int db_insert_submission(int problem_id, const std::string& file_path,
                         const std::string& file_hash) {
    pqxx::work tx(DBConnection::instance().conn());
    auto res = tx.exec_params(
        "INSERT INTO submissions(problem_id, file_path, file_hash, verdict, status) "
        "VALUES($1,$2,$3,'PENDING','pending') RETURNING id",
        problem_id, file_path, file_hash);
    tx.commit();
    return res[0]["id"].as<int>();
}

void db_update_submission(int id, const std::string& verdict,
                          double runtime_ms, const std::string& tc_results_json,
                          const std::string& ce_output, const std::string& status) {
    pqxx::work tx(DBConnection::instance().conn());
    tx.exec_params(
        "UPDATE submissions SET verdict=$1, runtime_ms=$2, tc_results=$3::jsonb, "
        "ce_output=$4, status=$5 WHERE id=$6",
        verdict, runtime_ms, tc_results_json, ce_output, status, id);
    tx.commit();
}

std::optional<Submission> db_find_by_hash(int problem_id, const std::string& hash) {
    pqxx::work tx(DBConnection::instance().conn());
    auto res = tx.exec_params(
        "SELECT * FROM submissions WHERE problem_id=$1 AND file_hash=$2 "
        "AND verdict != 'PENDING' LIMIT 1",
        problem_id, hash);
    if (res.empty()) return std::nullopt;
    return row_to_sub(res[0]);
}

std::vector<Submission> db_get_submissions(int problem_id,
                                           const std::string& verdict_filter) {
    pqxx::work tx(DBConnection::instance().conn());
    std::string q = "SELECT * FROM submissions WHERE 1=1";
    if (problem_id > 0)         q += " AND problem_id=" + std::to_string(problem_id);
    if (!verdict_filter.empty()) q += " AND verdict='" + verdict_filter + "'";
    q += " ORDER BY submitted_at DESC LIMIT 50";
    auto res = tx.exec(q);
    std::vector<Submission> out;
    for (const auto& r : res) out.push_back(row_to_sub(r));
    return out;
}