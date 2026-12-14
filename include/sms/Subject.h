#pragma once

#include <string>
#include <utility>

namespace sms {

// 课程（科目）：courseId|name
class Subject {
public:
    Subject() = default;
    Subject(std::string courseId, std::string name);

    const std::string& getCourseId() const { return courseId_; }
    const std::string& getName() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    std::string serialize() const;
    static Subject deserialize(const std::string& line);

private:
    std::string courseId_;
    std::string name_;
};

} // namespace sms
