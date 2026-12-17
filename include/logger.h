#ifndef SIS_LOGGER_H
#define SIS_LOGGER_H

#include <string>

namespace sis {

enum class LogLevel { Info, Warn, Error };

// Appends one line "YYYY-MM-DD HH:MM:SS [LEVEL] message" to the log file.
// The file is taken from the LOG_FILE environment variable
// (default: /tmp/sis.log). Logging never throws and never prints.
void log(LogLevel level, const std::string& message);

inline void log_info(const std::string& message) { log(LogLevel::Info, message); }
inline void log_warn(const std::string& message) { log(LogLevel::Warn, message); }
inline void log_error(const std::string& message) { log(LogLevel::Error, message); }

}  // namespace sis

#endif  // SIS_LOGGER_H
