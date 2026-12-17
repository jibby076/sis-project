// Small self-contained test runner (no external test framework).
//   sis_tests              run everything
//   sis_tests unit         run only tests whose name starts with "unit"
//   sis_tests integration  run only tests that need the database
#include "cli.h"
#include "database.h"
#include "repository.h"
#include "validation.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

}  // namespace

#define TEST(test_name)                                                  \
    static void test_name();                                             \
    static const bool registered_##test_name =                           \
        (registry().push_back({#test_name, test_name}), true);           \
    static void test_name()

#define CHECK(condition)                                                 \
    do {                                                                 \
        if (!(condition)) {                                              \
            throw std::runtime_error(std::string("CHECK failed: ") +     \
                                     #condition + " (line " +            \
                                     std::to_string(__LINE__) + ")");    \
        }                                                                \
    } while (0)

// ---------------------------------------------------------------- unit tests

TEST(unit_id_accepts_valid_numbers) {
    int id = 0;
    std::string error;
    CHECK(sis::validate_id("1001", id, error));
    CHECK(id == 1001);
    CHECK(sis::validate_id("2147483647", id, error));
    CHECK(id == 2147483647);
}

TEST(unit_id_rejects_bad_values) {
    int id = 0;
    std::string error;
    CHECK(!sis::validate_id("", id, error));
    CHECK(!sis::validate_id("0", id, error));
    CHECK(!sis::validate_id("-5", id, error));
    CHECK(!sis::validate_id("12ab", id, error));
    CHECK(!sis::validate_id("2147483648", id, error));
    CHECK(!sis::validate_id("99999999999999", id, error));
    CHECK(!error.empty());
}

TEST(unit_name_accepts_turkish_hyphen_apostrophe) {
    std::string error;
    CHECK(sis::validate_name("Ali", "Name", error));
    CHECK(sis::validate_name("Şeyma Nur", "Name", error));
    CHECK(sis::validate_name("Ayşe-Gül", "Name", error));
    CHECK(sis::validate_name("O'Brien", "Surname", error));
}

TEST(unit_name_rejects_bad_values) {
    std::string error;
    CHECK(!sis::validate_name("", "Name", error));
    CHECK(!sis::validate_name("Ali1", "Name", error));
    CHECK(!sis::validate_name("Ali; DROP TABLE students", "Name", error));
    CHECK(!sis::validate_name("-Ali", "Name", error));
    CHECK(!sis::validate_name(std::string(51, 'a'), "Name", error));
    CHECK(error.find("Name") != std::string::npos);
}

TEST(unit_department_rules) {
    std::string error;
    CHECK(sis::validate_department("CSE", error));
    CHECK(sis::validate_department("Computer Engineering", error));
    CHECK(sis::validate_department("Math & Physics", error));
    CHECK(!sis::validate_department("C", error));
    CHECK(!sis::validate_department("1CSE", error));
    CHECK(!sis::validate_department("CSE!", error));
}

TEST(unit_email_accepts_valid_addresses) {
    std::string error;
    CHECK(sis::validate_email("ali@school.edu", error));
    CHECK(sis::validate_email("ali.yilmaz+sis@stu.school.edu.tr", error));
}

TEST(unit_email_rejects_invalid_addresses) {
    std::string error;
    CHECK(!sis::validate_email("", error));
    CHECK(!sis::validate_email("no-at-sign", error));
    CHECK(!sis::validate_email("two@@signs.com", error));
    CHECK(!sis::validate_email("@school.edu", error));
    CHECK(!sis::validate_email("ali@school", error));
    CHECK(!sis::validate_email("ali@.edu", error));
    CHECK(!sis::validate_email("a li@school.edu", error));
    CHECK(!sis::validate_email("ali@school..edu", error));
}

TEST(unit_parse_options_reads_pairs) {
    sis::Options opts;
    std::string error;
    CHECK(sis::parse_options({"--id", "7", "--name", "Ali"}, {"id", "name"}, opts, error));
    CHECK(opts["id"] == "7");
    CHECK(opts["name"] == "Ali");
}

TEST(unit_parse_options_rejects_missing_value) {
    sis::Options opts;
    std::string error;
    CHECK(!sis::parse_options({"--id"}, {"id"}, opts, error));
    CHECK(!sis::parse_options({"--id", "--name", "Ali"}, {"id", "name"}, opts, error));
}

TEST(unit_parse_options_rejects_unknown_repeated_and_stray) {
    sis::Options opts;
    std::string error;
    CHECK(!sis::parse_options({"--color", "red"}, {"id"}, opts, error));
    opts.clear();
    CHECK(!sis::parse_options({"--id", "1", "--id", "2"}, {"id"}, opts, error));
    opts.clear();
    CHECK(!sis::parse_options({"hello"}, {"id"}, opts, error));
}

// --------------------------------------------------------- integration tests
// These need the real PostgreSQL database (same environment variables as the
// application). They only touch rows with id >= 2000000000 and clean up.

namespace {

struct Fixture {
    sis::Database db;
    sis::StudentRepository repo;

    Fixture() : db(), repo(db.connection()) {
        db.ensure_schema();
        clean();
    }
    ~Fixture() {
        try {
            clean();
        } catch (...) {
        }
    }
    void clean() {
        pqxx::work tx{db.connection()};
        tx.exec("DELETE FROM students WHERE id >= 2000000000");
        tx.commit();
    }
};

sis::Student make_student(int n) {
    sis::Student s;
    s.id = 2000000000 + n;
    s.name = "Test";
    s.surname = "User" + std::string(1, static_cast<char>('A' + n));
    s.department = "CSE";
    s.email = "it_" + std::to_string(n) + "@test.local";
    return s;
}

const sis::Student* find_student(const std::vector<sis::Student>& all, int id) {
    for (const auto& s : all) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

}  // namespace

TEST(integration_add_then_list) {
    Fixture f;
    const sis::Student s = make_student(1);
    CHECK(f.repo.add(s) == sis::Status::Ok);
    const auto all = f.repo.list();
    const sis::Student* found = find_student(all, s.id);
    CHECK(found != nullptr);
    CHECK(found->email == s.email);
    CHECK(found->department == "CSE");
}

TEST(integration_duplicate_id_is_rejected) {
    Fixture f;
    CHECK(f.repo.add(make_student(1)) == sis::Status::Ok);
    sis::Student again = make_student(1);
    again.email = "other@test.local";
    CHECK(f.repo.add(again) == sis::Status::DuplicateId);
}

TEST(integration_duplicate_email_is_rejected) {
    Fixture f;
    CHECK(f.repo.add(make_student(1)) == sis::Status::Ok);
    sis::Student other = make_student(2);
    other.email = make_student(1).email;
    CHECK(f.repo.add(other) == sis::Status::DuplicateEmail);
}

TEST(integration_update_changes_only_given_fields) {
    Fixture f;
    const sis::Student s = make_student(1);
    CHECK(f.repo.add(s) == sis::Status::Ok);
    sis::StudentUpdate changes;
    changes.email = "new_1@test.local";
    CHECK(f.repo.update(s.id, changes) == sis::Status::Ok);
    const auto all = f.repo.list();
    const sis::Student* found = find_student(all, s.id);
    CHECK(found != nullptr);
    CHECK(found->email == "new_1@test.local");
    CHECK(found->surname == s.surname);
}

TEST(integration_update_unknown_id_not_found) {
    Fixture f;
    sis::StudentUpdate changes;
    changes.name = "Nobody";
    CHECK(f.repo.update(2000000099, changes) == sis::Status::NotFound);
}

TEST(integration_failed_update_is_rolled_back) {
    Fixture f;
    CHECK(f.repo.add(make_student(1)) == sis::Status::Ok);
    CHECK(f.repo.add(make_student(2)) == sis::Status::Ok);
    sis::StudentUpdate changes;
    changes.name = "Changed";                 // applied first ...
    changes.email = make_student(1).email;    // ... then this one fails
    CHECK(f.repo.update(make_student(2).id, changes) == sis::Status::DuplicateEmail);
    const auto all = f.repo.list();
    const sis::Student* found = find_student(all, make_student(2).id);
    CHECK(found != nullptr);
    CHECK(found->name == "Test");  // the name change was rolled back too
}

TEST(integration_delete_removes_student) {
    Fixture f;
    const sis::Student s = make_student(1);
    CHECK(f.repo.add(s) == sis::Status::Ok);
    CHECK(f.repo.remove(s.id) == sis::Status::Ok);
    CHECK(find_student(f.repo.list(), s.id) == nullptr);
}

TEST(integration_delete_unknown_id_not_found) {
    Fixture f;
    CHECK(f.repo.remove(2000000099) == sis::Status::NotFound);
}

// ------------------------------------------------------------------- runner

int main(int argc, char** argv) {
    const std::string filter = argc > 1 ? argv[1] : "";
    int passed = 0;
    int failed = 0;
    for (const auto& test : registry()) {
        if (!filter.empty() && std::string(test.name).rfind(filter, 0) != 0) {
            continue;
        }
        try {
            test.fn();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "[FAIL] " << test.name << ": " << e.what() << '\n';
        }
    }
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
