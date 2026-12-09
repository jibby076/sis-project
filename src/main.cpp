#include "database.h"

#include <iostream>

int main() {
    try {
        sis::Database db;
        db.ensure_schema();
        std::cout << "Database ready: table 'students' exists." << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Database error: " << e.what() << std::endl;
        return 1;
    }
}
