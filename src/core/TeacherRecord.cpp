#include "sms/TeacherRecord.h"

#include <sstream>
#include <vector>

#include "sms/common.h"

namespace sms {

namespace {

std::string fieldOrDash(const std::string& value) {
    return value.empty() ? "-" : value;
}

std::string readField(const std::string& value) {
    return value == "-" ? "" : value;
}

} // namespace

std::string TeacherRecord::serialize() const {
    return teacherId + "|" + fieldOrDash(name) + "|" + fieldOrDash(phone);
}

TeacherRecord TeacherRecord::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }

    if (parts.size() != 3) {
        throw SmsException("教师记录格式错误：" + line);
    }

    TeacherRecord record;
    record.teacherId = readField(parts[0]);
    record.name = readField(parts[1]);
    record.phone = readField(parts[2]);

    if (record.teacherId.empty()) {
        throw SmsException("教师记录缺少工号：" + line);
    }
    return record;
}

} // namespace sms
