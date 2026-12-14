#include "sms/Score.h"

#include <algorithm>
#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>
#include <utility>
#include <vector>

#include "sms/common.h"

namespace sms {

Score::Score(std::string studentId, std::string courseId, double value)
    : studentId_(std::move(studentId)), courseId_(std::move(courseId)) {
    setValue(value);
}

void Score::checkRange(double value) {
    // 写成 !(value >= 0 && value <= 100) 可以同时拦住 NaN
    if (!(value >= 0.0 && value <= 100.0)) {
        throw SmsException("分数必须在 0—100 之间");
    }
}

void Score::setValue(double value) {
    checkRange(value);
    value_ = value;
}

Score& Score::operator++() {
    value_ = std::min(100.0, value_ + 1.0);
    return *this;
}

Score Score::operator++(int) {
    Score old = *this;
    ++(*this);
    return old;
}

Score& Score::operator--() {
    value_ = std::max(0.0, value_ - 1.0);
    return *this;
}

Score Score::operator--(int) {
    Score old = *this;
    --(*this);
    return old;
}

Score& Score::operator+=(double delta) {
    setValue(value_ + delta);   // 先校验后修改，异常时对象不被污染
    return *this;
}

bool Score::operator==(const Score& other) const {
    return studentId_ == other.studentId_ && courseId_ == other.courseId_;
}

bool Score::operator<(const Score& other) const {
    if (value_ != other.value_) {
        return value_ < other.value_;
    }
    if (studentId_ != other.studentId_) {
        return studentId_ < other.studentId_;
    }
    return courseId_ < other.courseId_;
}

Score::operator double() const {
    return value_;
}

std::ostream& operator<<(std::ostream& os, const Score& score) {
    const auto flags = os.flags();
    const auto precision = os.precision();

    os << score.studentId_ << ' ' << score.courseId_ << ' '
       << std::fixed << std::setprecision(1) << score.value_;

    os.flags(flags);
    os.precision(precision);
    return os;
}

std::istream& operator>>(std::istream& is, Score& score) {
    std::string studentId;
    std::string courseId;
    double value = 0.0;

    if (!(is >> studentId >> courseId >> value)) {
        return is;   // 格式错误，failbit 已置位
    }

    try {
        score = Score(studentId, courseId, value);
    } catch (const SmsException&) {
        is.setstate(std::ios::failbit);
    }
    return is;
}

std::string Score::serialize() const {
    return studentId_ + "|" + courseId_ + "|" + std::to_string(value_);
}

Score Score::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }

    if (parts.size() != 3) {
        throw SmsException("成绩记录格式错误：" + line);
    }

    double value = 0.0;
    try {
        value = std::stod(parts[2]);
    } catch (const std::exception&) {
        throw SmsException("成绩记录的分数字段非法：" + line);
    }

    return Score(parts[0], parts[1], value);
}

} // namespace sms
