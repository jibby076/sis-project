#include <pqxx/pqxx>

#include <cstdlib>
#include <iostream>
#include <string>

static std::string env_or(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return value ? value : fallback;
}

int main() {
    const std::string conninfo =
        "host=" + env_or("DB_HOST", "localhost") +
        " port=" + env_or("DB_PORT", "5432") +
        " dbname=" + env_or("POSTGRES_DB", "sis_db") +
        " user=" + env_or("POSTGRES_USER", "sis_user") +
        " password=" + env_or("POSTGRES_PASSWORD", "");

    try {
        pqxx::connection conn{conninfo};
        pqxx::work tx{conn};
        std::cout << "Connected to: "
                  << tx.query_value<std::string>("SELECT version()")
                  << std::endl;
        tx.commit();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << std::endl;
        return 1;
    }
}
