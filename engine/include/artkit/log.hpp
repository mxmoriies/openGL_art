#pragma once

#include <cstdio>
#include <string>

namespace artkit {

inline void logInfo(const std::string& message) {
    std::fprintf(stdout, "[artkit] %s\n", message.c_str());
    std::fflush(stdout);
}

inline void logWarn(const std::string& message) {
    std::fprintf(stdout, "[artkit][warn] %s\n", message.c_str());
    std::fflush(stdout);
}

inline void logError(const std::string& message) {
    std::fprintf(stderr, "[artkit][error] %s\n", message.c_str());
    std::fflush(stderr);
}

} // namespace artkit
