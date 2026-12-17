#include "sms/Subject.h"

#include <sstream>
#include <utility>
#include <vector>

#include "sms/common.h"

namespace sms {

Subject::Subject(std::string courseId, std::string name)
    : courseId_(std::move(courseId)), name_(std::move(name)) {}

std::string Subject::serialize() const {
    return courseId_ + "|" + name_;
}//课程号|名称

Subject Subject::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }

    if (parts.size() != 2 || parts[0].empty() || parts[1].empty()) {
        throw SmsException("课程记录格式错误：" + line);
    }
    return Subject(parts[0], parts[1]);
}

} // namespace sms
