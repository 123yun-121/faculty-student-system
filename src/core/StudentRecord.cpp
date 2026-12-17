#include "sms/StudentRecord.h"

#include <sstream>
#include <vector>

#include "sms/common.h"

namespace sms {

namespace {

std::string fieldOrDash(const std::string& value) {
    return value.empty() ? "-" : value;
}//避免||连续，放个—占位

std::string readField(const std::string& value) {
    return value == "-" ? "" : value;
}//读取被占位后的数据

} // namespace

std::string StudentRecord::serialize() const {
    return studentId + "|" + fieldOrDash(name) + "|" + fieldOrDash(gender) +
           "|" + fieldOrDash(grade) + "|" + fieldOrDash(phone);
}//除了id其他数据可以是空格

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

    StudentRecord record;//最后的可输出结果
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
