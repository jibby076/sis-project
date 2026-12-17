#include "cli.h"

#include "database.h"
#include "logger.h"
#include "repository.h"
#include "validation.h"

#include <algorithm>
#include <iostream>

namespace sis {

namespace {

void print_usage(std::ostream& out) {
    out << "Student Information System\n"
           "\n"
           "Usage:\n"
           "  sis add    --id N --name X --surname X --dept X --email X\n"
           "  sis list\n"
           "  sis update --id N [--name X] [--surname X] [--dept X] [--email X]\n"
           "  sis delete --id N\n"
           "  sis help\n";
}

// Number of characters (not bytes) in a UTF-8 string, so that tables line up
// even with letters such as "Ş" or "ı".
std::size_t display_width(const std::string& text) {
    std::size_t width = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            ++width;
        }
    }
    return width;
}

// Prints a validation error, logs it and returns the "bad input" exit code.
int bad_input(const std::string& message) {
    std::cerr << "Error: " << message << '\n';
    log_warn("Invalid input: " + message);
    return 2;
}

// Opens the database, makes sure the table exists and runs `action`.
template <typename Action>
int with_repository(Action action) {
    try {
        Database db;
        db.ensure_schema();
        StudentRepository repo(db.connection());
        return action(repo);
    } catch (const std::exception& e) {
        log_error(std::string("Database error: ") + e.what());
        std::cerr << "Database error: " << e.what() << '\n';
        return 1;
    }
}

int report(Status status, int id, const std::string& success_message) {
    switch (status) {
        case Status::Ok:
            std::cout << success_message << '\n';
            return 0;
        case Status::NotFound:
            std::cerr << "Error: no student with ID " << id << ".\n";
            return 1;
        case Status::DuplicateId:
            std::cerr << "Error: a student with ID " << id << " already exists.\n";
            return 1;
        case Status::DuplicateEmail:
            std::cerr << "Error: that email is already used by another student.\n";
            return 1;
    }
    return 1;
}

int cmd_add(const std::vector<std::string>& args) {
    Options opts;
    std::string error;
    if (!parse_options(args, {"id", "name", "surname", "dept", "email"}, opts, error)) {
        return bad_input(error);
    }
    for (const char* key : {"id", "name", "surname", "dept", "email"}) {
        if (opts.count(key) == 0) {
            return bad_input(std::string("Missing required option --") + key + ".");
        }
    }
    Student s;
    if (!validate_id(opts["id"], s.id, error) ||
        !validate_name(opts["name"], "Name", error) ||
        !validate_name(opts["surname"], "Surname", error) ||
        !validate_department(opts["dept"], error) ||
        !validate_email(opts["email"], error)) {
        return bad_input(error);
    }
    s.name = opts["name"];
    s.surname = opts["surname"];
    s.department = opts["dept"];
    s.email = opts["email"];

    return with_repository([&](StudentRepository& repo) {
        return report(repo.add(s), s.id,
                      "Student " + std::to_string(s.id) + " added.");
    });
}

int cmd_list(const std::vector<std::string>& args) {
    Options opts;
    std::string error;
    if (!parse_options(args, {}, opts, error)) {
        return bad_input(error);
    }
    return with_repository([](StudentRepository& repo) {
        const std::vector<Student> students = repo.list();
        if (students.empty()) {
            std::cout << "No students found.\n";
            return 0;
        }
        std::size_t w_name = 4, w_surname = 7, w_dept = 10;
        for (const auto& s : students) {
            w_name = std::max(w_name, display_width(s.name));
            w_surname = std::max(w_surname, display_width(s.surname));
            w_dept = std::max(w_dept, display_width(s.department));
        }
        auto pad = [](const std::string& text, std::size_t width) {
            const std::size_t used = display_width(text);
            return text + std::string(width > used ? width - used : 0, ' ');
        };
        std::cout << pad("ID", 11) << pad("NAME", w_name + 2)
                  << pad("SURNAME", w_surname + 2) << pad("DEPARTMENT", w_dept + 2)
                  << "EMAIL\n";
        for (const auto& s : students) {
            std::cout << pad(std::to_string(s.id), 11) << pad(s.name, w_name + 2)
                      << pad(s.surname, w_surname + 2) << pad(s.department, w_dept + 2)
                      << s.email << '\n';
        }
        std::cout << students.size() << " student(s).\n";
        return 0;
    });
}

int cmd_update(const std::vector<std::string>& args) {
    Options opts;
    std::string error;
    if (!parse_options(args, {"id", "name", "surname", "dept", "email"}, opts, error)) {
        return bad_input(error);
    }
    if (opts.count("id") == 0) {
        return bad_input("Missing required option --id.");
    }
    int id = 0;
    if (!validate_id(opts["id"], id, error)) {
        return bad_input(error);
    }
    StudentUpdate changes;
    if (opts.count("name")) {
        if (!validate_name(opts["name"], "Name", error)) return bad_input(error);
        changes.name = opts["name"];
    }
    if (opts.count("surname")) {
        if (!validate_name(opts["surname"], "Surname", error)) return bad_input(error);
        changes.surname = opts["surname"];
    }
    if (opts.count("dept")) {
        if (!validate_department(opts["dept"], error)) return bad_input(error);
        changes.department = opts["dept"];
    }
    if (opts.count("email")) {
        if (!validate_email(opts["email"], error)) return bad_input(error);
        changes.email = opts["email"];
    }
    if (!changes.name && !changes.surname && !changes.department && !changes.email) {
        return bad_input("Nothing to update. Give at least one of --name, --surname, --dept, --email.");
    }
    return with_repository([&](StudentRepository& repo) {
        return report(repo.update(id, changes), id,
                      "Student " + std::to_string(id) + " updated.");
    });
}

int cmd_delete(const std::vector<std::string>& args) {
    Options opts;
    std::string error;
    if (!parse_options(args, {"id"}, opts, error)) {
        return bad_input(error);
    }
    if (opts.count("id") == 0) {
        return bad_input("Missing required option --id.");
    }
    int id = 0;
    if (!validate_id(opts["id"], id, error)) {
        return bad_input(error);
    }
    return with_repository([&](StudentRepository& repo) {
        return report(repo.remove(id), id,
                      "Student " + std::to_string(id) + " deleted.");
    });
}

}  // namespace

bool parse_options(const std::vector<std::string>& args,
                   const std::set<std::string>& allowed, Options& out,
                   std::string& error) {
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& token = args[i];
        if (token.rfind("--", 0) != 0 || token.size() < 3) {
            error = "Unexpected argument '" + token + "'.";
            return false;
        }
        const std::string key = token.substr(2);
        if (allowed.count(key) == 0) {
            error = "Unknown option '--" + key + "'.";
            return false;
        }
        if (i + 1 >= args.size() || args[i + 1].rfind("--", 0) == 0) {
            error = "Option '--" + key + "' needs a value.";
            return false;
        }
        if (out.count(key) != 0) {
            error = "Option '--" + key + "' was given twice.";
            return false;
        }
        out[key] = args[++i];
    }
    return true;
}

int run(const std::vector<std::string>& args) {
    if (args.empty()) {
        print_usage(std::cerr);
        return 2;
    }
    const std::string& command = args[0];
    const std::vector<std::string> rest(args.begin() + 1, args.end());

    if (command == "help" || command == "--help" || command == "-h") {
        print_usage(std::cout);
        return 0;
    }
    if (command == "add") return cmd_add(rest);
    if (command == "list") return cmd_list(rest);
    if (command == "update") return cmd_update(rest);
    if (command == "delete") return cmd_delete(rest);

    std::cerr << "Error: unknown command '" << command << "'.\n\n";
    print_usage(std::cerr);
    return 2;
}

}  // namespace sis
