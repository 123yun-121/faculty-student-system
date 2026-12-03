#pragma once

#include <string>
#include <utility>

namespace sms {

// 科目：如 "C++程序设计"
class Subject {
public:
    Subject() = default;
    explicit Subject(std::string name) : name_(std::move(name)) {}

    const std::string& getName() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }

    std::string serialize() const;
    static Subject deserialize(const std::string& line);

private:
    std::string name_;
};

} // namespace sms
