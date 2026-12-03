#include "sms/Security.h"

#include <cstdint>
#include <iomanip>
#include <sstream>

namespace sms {

std::string Security::hash(const std::string& raw) {
    // FNV-1a 64 位：实现简单、结果稳定，适合课程项目
    std::uint64_t value = 14695981039346656037ULL;
    for (unsigned char c : raw) {
        value ^= static_cast<std::uint64_t>(c);
        value *= 1099511628211ULL;
    }

    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << value;
    return oss.str();
}

bool Security::verify(const std::string& raw, const std::string& hash) {
    return Security::hash(raw) == hash;
}

} // namespace sms
