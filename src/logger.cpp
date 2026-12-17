#include "logger.h"

#include <cstdlib>
#include <ctime>
#include <fstream>

namespace sis {

namespace {

const char* level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Info: return "INFO";
        case LogLevel::Warn: return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "INFO";
}

std::string timestamp() {
    std::time_t now = std::time(nullptr);
    std::tm parts{};
    localtime_r(&now, &parts);
    char buffer[32];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d %H:%M:%S", &parts);
    return buffer;
}

}  // namespace

void log(LogLevel level, const std::string& message) {
    const char* path = std::getenv("LOG_FILE");
    std::ofstream out(path && *path ? path : "/tmp/sis.log", std::ios::app);
    if (!out) {
        return;
    }
    out << timestamp() << " [" << level_name(level) << "] " << message << '\n';
}

}  // namespace sis
