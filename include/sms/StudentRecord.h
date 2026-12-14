#pragma once

#include <string>

namespace sms {

// students.txt 的一行：studentId|name|gender|grade|phone
// studentId 与 users.txt 的 account 相同；班级关系放在 classes.txt
struct StudentRecord {
    std::string studentId;
    std::string name;
    std::string gender;
    std::string grade;
    std::string phone;

    std::string serialize() const;
    static StudentRecord deserialize(const std::string& line);
};

} // namespace sms
