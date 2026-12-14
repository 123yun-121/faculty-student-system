#include "sms/StudentRecord.h"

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

std::string StudentRecord::serialize() const {
    return studentId + "|" + fieldOrDash(name) + "|" + fieldOrDash(gender) +
           "|" + fieldOrDash(grade) + "|" + fieldOrDash(phone);
}

StudentRecord StudentRecord::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }

    if (parts.size() != 5) {
        throw SmsException("学生记录格式错误：" + line);
    }

    StudentRecord record;
    record.studentId = readField(parts[0]);
    record.name = readField(parts[1]);
    record.gender = readField(parts[2]);
    record.grade = readField(parts[3]);
    record.phone = readField(parts[4]);

    if (record.studentId.empty()) {
        throw SmsException("学生记录缺少学号：" + line);
    }
    return record;
}

} // namespace sms
