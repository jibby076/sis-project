#ifndef SIS_DATABASE_H
#define SIS_DATABASE_H

#include <pqxx/pqxx>

#include <string>

namespace sis {

// Builds the PostgreSQL connection string from environment variables.
std::string build_connection_string();

class Database {
public:
    // Opens the connection. Throws std::exception on failure.
    Database();

    // Creates the students table if it does not exist yet.
    void ensure_schema();

    pqxx::connection& connection() { return conn_; }

private:
    pqxx::connection conn_;
};

}  // namespace sis

#endif  // SIS_DATABASE_H
