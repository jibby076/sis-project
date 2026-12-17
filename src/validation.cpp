#include "validation.h"

#include <cstddef>

namespace sis {

namespace {

bool is_ascii_letter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_digit(unsigned char c) { return c >= '0' && c <= '9'; }

// Bytes >= 0x80 are parts of UTF-8 characters (for example Turkish letters)
// and are accepted as letters.
bool is_letter(unsigned char c) { return is_ascii_letter(c) || c >= 0x80; }

}  // namespace

bool validate_id(const std::string& text, int& id, std::string& error) {
    if (text.empty()) {
        error = "ID must not be empty.";
        return false;
    }
    for (unsigned char c : text) {
        if (!is_digit(c)) {
            error = "ID must contain digits only.";
            return false;
        }
    }
    if (text.size() > 10) {
        error = "ID must be between 1 and 2147483647.";
        return false;
    }
    const long long value = std::stoll(text);
    if (value < 1 || value > 2147483647LL) {
        error = "ID must be between 1 and 2147483647.";
        return false;
    }
    id = static_cast<int>(value);
    return true;
}

bool validate_name(const std::string& text, const std::string& label,
                   std::string& error) {
    if (text.empty()) {
        error = label + " must not be empty.";
        return false;
    }
    if (text.size() > 50) {
        error = label + " must be at most 50 characters.";
        return false;
    }
    if (!is_letter(static_cast<unsigned char>(text.front())) ||
        !is_letter(static_cast<unsigned char>(text.back()))) {
        error = label + " must start and end with a letter.";
        return false;
    }
    for (unsigned char c : text) {
        if (!is_letter(c) && c != ' ' && c != '-' && c != '\'') {
            error = label + " may contain only letters, spaces, hyphens and apostrophes.";
            return false;
        }
    }
    return true;
}

bool validate_department(const std::string& text, std::string& error) {
    if (text.size() < 2 || text.size() > 50) {
        error = "Department must be between 2 and 50 characters.";
        return false;
    }
    if (!is_letter(static_cast<unsigned char>(text.front()))) {
        error = "Department must start with a letter.";
        return false;
    }
    for (unsigned char c : text) {
        if (!is_letter(c) && !is_digit(c) && c != ' ' && c != '-' && c != '&') {
            error = "Department may contain only letters, digits, spaces, hyphens and '&'.";
            return false;
        }
    }
    return true;
}

bool validate_email(const std::string& text, std::string& error) {
    if (text.empty() || text.size() > 100) {
        error = "Email must be between 1 and 100 characters.";
        return false;
    }
    const std::size_t at = text.find('@');
    if (at == std::string::npos || at != text.rfind('@')) {
        error = "Email must contain exactly one '@'.";
        return false;
    }
    const std::string local = text.substr(0, at);
    const std::string domain = text.substr(at + 1);
    if (local.empty() || domain.empty()) {
        error = "Email must have text before and after the '@'.";
        return false;
    }
    for (unsigned char c : local) {
        if (!is_ascii_letter(c) && !is_digit(c) && c != '.' && c != '_' &&
            c != '%' && c != '+' && c != '-') {
            error = "Email contains an invalid character before the '@'.";
            return false;
        }
    }
    for (unsigned char c : domain) {
        if (!is_ascii_letter(c) && !is_digit(c) && c != '.' && c != '-') {
            error = "Email contains an invalid character after the '@'.";
            return false;
        }
    }
    if (local.front() == '.' || local.back() == '.' ||
        domain.front() == '.' || domain.back() == '.' ||
        domain.find("..") != std::string::npos ||
        local.find("..") != std::string::npos ||
        domain.find('.') == std::string::npos) {
        error = "Email format is not valid (example: name@school.edu).";
        return false;
    }
    return true;
}

}  // namespace sis
