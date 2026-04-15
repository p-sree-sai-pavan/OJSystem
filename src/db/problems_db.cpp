#include "problems_db.h"
#include "db_connection.h"
#include <pqxx/pqxx>
#include <sstream>

static Problem row_to_problem(const pqxx::row& r) {
    Problem p;
    p.id              = r["id"].as<int>();
    p.title           = r["title"].as<std::string>();
    p.description     = r["description"].as<std::string>();
    p.difficulty      = r["difficulty"].as<std::string>();
    p.time_limit_ms   = r["time_limit_ms"].as<int>();
    p.memory_limit_mb = r["memory_limit_mb"].as<int>();
    p.use_float_eps   = r["use_float_eps"].as<bool>();
    p.float_epsilon   = r["float_epsilon"].as<double>();
    p.checker_path    = r["checker_path"].is_null() ? "" : r["checker_path"].as<std::string>();

    // parse TEXT[] tags
    if (!r["tags"].is_null()) {
        std::string raw = r["tags"].as<std::string>(); // e.g. {dp,graphs}
        raw = raw.substr(1, raw.size() - 2);           // strip {}
        std::stringstream ss(raw);
        std::string tag;
        while (std::getline(ss, tag, ','))
            if (!tag.empty()) p.tags.push_back(tag);
    }
    return p;
}

std::vector<Problem> db_get_all_problems() {
    pqxx::work tx(DBConnection::instance().conn());
    auto res = tx.exec("SELECT * FROM problems ORDER BY id");
    std::vector<Problem> out;
    for (const auto& r : res) out.push_back(row_to_problem(r));
    return out;
}

std::optional<Problem> db_get_problem(int id) {
    pqxx::work tx(DBConnection::instance().conn());
    auto res = tx.exec_params("SELECT * FROM problems WHERE id=$1", id);
    if (res.empty()) return std::nullopt;
    return row_to_problem(res[0]);
}

std::vector<TestCase> db_get_testcases(int problem_id) {
    pqxx::work tx(DBConnection::instance().conn());
    auto res = tx.exec_params(
        "SELECT * FROM test_cases WHERE problem_id=$1 ORDER BY tc_order",
        problem_id);
    std::vector<TestCase> out;
    for (const auto& r : res) {
        TestCase tc;
        tc.id         = r["id"].as<int>();
        tc.problem_id = r["problem_id"].as<int>();
        tc.input      = r["input"].as<std::string>();
        tc.expected   = r["expected"].as<std::string>();
        tc.is_hidden  = r["is_hidden"].as<bool>();
        tc.tc_order   = r["tc_order"].as<int>();
        out.push_back(tc);
    }
    return out;
}

double db_acceptance_rate(int problem_id) {
    pqxx::work tx(DBConnection::instance().conn());
    auto res = tx.exec_params(
        "SELECT COUNT(*) FILTER (WHERE verdict='AC') AS ac, COUNT(*) AS total "
        "FROM submissions WHERE problem_id=$1", problem_id);
    int ac    = res[0]["ac"].as<int>();
    int total = res[0]["total"].as<int>();
    return total == 0 ? 0.0 : (100.0 * ac / total);
}