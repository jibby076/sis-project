#ifndef SIS_VALIDATION_H
#define SIS_VALIDATION_H

#include <string>

namespace sis {

// Each function returns true when the value is acceptable. Otherwise it
// returns false and stores a readable reason in `error`.

// ID: digits only, between 1 and 2147483647. The number is stored in `id`.
bool validate_id(const std::string& text, int& id, std::string& error);

// Name or surname: 1-50 characters, letters, spaces, hyphens, apostrophes.
// `label` is used in the error message ("Name", "Surname").
bool validate_name(const std::string& text, const std::string& label,
                   std::string& error);

// Department: 2-50 characters, letters, digits, spaces, hyphens, ampersands.
bool validate_department(const std::string& text, std::string& error);

// Email: simple structural check, at most 100 characters.
bool validate_email(const std::string& text, std::string& error);

}  // namespace sis

#endif  // SIS_VALIDATION_H
