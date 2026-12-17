#include "repository.h"

#include "logger.h"

namespace sis {

namespace {

// A unique violation is either the primary key (id) or the email constraint.
Status classify(const pqxx::unique_violation& error) {
    const std::string message = error.what();
    if (message.find("students_email_key") != std::string::npos) {
        return Status::DuplicateEmail;
    }
    return Status::DuplicateId;
}

}  // namespace

Status StudentRepository::add(const Student& s) {
    try {
        pqxx::work tx{conn_};
        tx.exec_params(
            "INSERT INTO students (id, name, surname, department, email) "
            "VALUES ($1, $2, $3, $4, $5)",
            s.id, s.name, s.surname, s.department, s.email);
        tx.commit();
        log_info("Added student id=" + std::to_string(s.id));
        return Status::Ok;
    } catch (const pqxx::unique_violation& error) {
        const Status status = classify(error);
        log_warn("Add rejected for id=" + std::to_string(s.id) +
                 (status == Status::DuplicateEmail ? " (duplicate email)"
                                                   : " (duplicate id)"));
        return status;
    }
}

std::vector<Student> StudentRepository::list() {
    pqxx::work tx{conn_};
    const pqxx::result rows = tx.exec(
        "SELECT id, name, surname, department, email FROM students ORDER BY id");
    tx.commit();

    std::vector<Student> students;
    for (const auto& row : rows) {
        Student s;
        s.id = row["id"].as<int>();
        s.name = row["name"].as<std::string>();
        s.surname = row["surname"].as<std::string>();
        s.department = row["department"].as<std::string>();
        s.email = row["email"].as<std::string>();
        students.push_back(s);
    }
    log_info("Listed " + std::to_string(students.size()) + " student(s)");
    return students;
}

Status StudentRepository::update(int id, const StudentUpdate& changes) {
    try {
        pqxx::work tx{conn_};
        const pqxx::result found =
            tx.exec_params("SELECT 1 FROM students WHERE id = $1", id);
        if (found.empty()) {
            tx.abort();
            log_warn("Update failed, no student with id=" + std::to_string(id));
            return Status::NotFound;
        }
        // Several statements in ONE transaction: if a later one fails
        // (for example a duplicate email) the earlier ones are rolled back.
        if (changes.name) {
            tx.exec_params("UPDATE students SET name = $1 WHERE id = $2",
                           *changes.name, id);
        }
        if (changes.surname) {
            tx.exec_params("UPDATE students SET surname = $1 WHERE id = $2",
                           *changes.surname, id);
        }
        if (changes.department) {
            tx.exec_params("UPDATE students SET department = $1 WHERE id = $2",
                           *changes.department, id);
        }
        if (changes.email) {
            tx.exec_params("UPDATE students SET email = $1 WHERE id = $2",
                           *changes.email, id);
        }
        tx.commit();
        log_info("Updated student id=" + std::to_string(id));
        return Status::Ok;
    } catch (const pqxx::unique_violation& error) {
        const Status status = classify(error);
        log_warn("Update rolled back for id=" + std::to_string(id) +
                 " (duplicate email)");
        return status;
    }
}

Status StudentRepository::remove(int id) {
    pqxx::work tx{conn_};
    const pqxx::result result =
        tx.exec_params("DELETE FROM students WHERE id = $1", id);
    if (result.affected_rows() == 0) {
        tx.abort();
        log_warn("Delete failed, no student with id=" + std::to_string(id));
        return Status::NotFound;
    }
    tx.commit();
    log_info("Deleted student id=" + std::to_string(id));
    return Status::Ok;
}

}  // namespace sis
