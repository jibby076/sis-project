#include "database.h"

#include <cstdlib>

namespace sis {

namespace {

std::string env_or(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return value ? value : fallback;
}

}  // namespace

std::string build_connection_string() {
    return "host=" + env_or("DB_HOST", "localhost") +
           " port=" + env_or("DB_PORT", "5432") +
           " dbname=" + env_or("POSTGRES_DB", "sis_db") +
           " user=" + env_or("POSTGRES_USER", "sis_user") +
           " password=" + env_or("POSTGRES_PASSWORD", "");
}

Database::Database() : conn_(build_connection_string()) {}

void Database::ensure_schema() {
    pqxx::work tx{conn_};
    tx.exec0(
        "CREATE TABLE IF NOT EXISTS students ("
        "id INTEGER PRIMARY KEY, "
        "name VARCHAR(50) NOT NULL, "
        "surname VARCHAR(50) NOT NULL, "
        "department VARCHAR(50) NOT NULL, "
        "email VARCHAR(100) NOT NULL UNIQUE)");
    tx.commit();
}

}  // namespace sis
