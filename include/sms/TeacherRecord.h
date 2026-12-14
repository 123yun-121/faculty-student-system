#pragma once

#include <string>

namespace sms {

// teachers.txt 的一行：teacherId|name|phone
// teacherId 与 users.txt 的 account 相同；所辖班级由 classes.txt 决定
struct TeacherRecord {
    std::string teacherId;
    std::string name;
    std::string phone;

    std::string serialize() const;
    static TeacherRecord deserialize(const std::string& line);
};

} // namespace sms
