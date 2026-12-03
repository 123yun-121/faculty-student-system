#include "sms/Subject.h"

#include "sms/common.h"

namespace sms {

std::string Subject::serialize() const {
    return name_;
}

Subject Subject::deserialize(const std::string& line) {
    if (line.empty()) {
        throw SmsException("科目记录为空");
    }
    return Subject(line);
}

} // namespace sms
