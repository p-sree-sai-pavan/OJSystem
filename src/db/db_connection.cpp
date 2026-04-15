#include "db_connection.h"
#include <stdexcept>

DBConnection& DBConnection::instance() {
    static DBConnection inst;
    return inst;
}

void DBConnection::connect(const nlohmann::json& cfg) {
    std::string cs =
        "host="     + cfg["host"].get<std::string>() +
        " port="    + std::to_string(cfg["port"].get<int>()) +
        " dbname="  + cfg["name"].get<std::string>() +
        " user="    + cfg["user"].get<std::string>() +
        " password="+ cfg["password"].get<std::string>();
    conn_ = std::make_unique<pqxx::connection>(cs);
}

pqxx::connection& DBConnection::conn() {
    if (!conn_ || !conn_->is_open())
        throw std::runtime_error("DB not connected");
    return *conn_;
}