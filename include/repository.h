#ifndef SIS_REPOSITORY_H
#define SIS_REPOSITORY_H

#include <pqxx/pqxx>

#include <optional>
#include <string>
#include <vector>

namespace sis {

struct Student {
    int id = 0;
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

// Fields to change in an update. A field that is not set stays unchanged.
struct StudentUpdate {
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;
};

enum class Status { Ok, NotFound, DuplicateId, DuplicateEmail };

// All database access for students. Every operation runs in its own
// transaction: it is committed on success and rolled back on any failure.
// All values are passed as query parameters, never pasted into the SQL text.
class StudentRepository {
public:
    explicit StudentRepository(pqxx::connection& conn) : conn_(conn) {}

    Status add(const Student& student);
    std::vector<Student> list();
    Status update(int id, const StudentUpdate& changes);
    Status remove(int id);

private:
    pqxx::connection& conn_;
};

}  // namespace sis

#endif  // SIS_REPOSITORY_H
