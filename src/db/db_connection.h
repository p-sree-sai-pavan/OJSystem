#pragma once
#include <pqxx/pqxx>
#include <string>
#include <nlohmann/json.hpp>

class DBConnection {
public:
    static DBConnection& instance();

    pqxx::connection& conn();
    void connect(const nlohmann::json& cfg);

private:
    DBConnection() = default;
    std::unique_ptr<pqxx::connection> conn_;
};