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
//成绩控制在0~100之间
void Score::checkRange(double value) {
    //可以同时拦截浮点数
    if (!(value >= 0.0 && value <= 100.0)) {
        throw SmsException("分数必须在 0—100 之间");
    }
}

void Score::setValue(double value) {
    checkRange(value);
    value_ = value;
}//记录成绩
//运算符重载
Score& Score::operator++() {
    value_ = std::min(100.0, value_ + 1.0);
    return *this;
}//前置++，+1返回新值

Score Score::operator++(int) {
    Score old = *this;
    ++(*this);
    return old;
}//后置++，+1返回旧值

Score& Score::operator--() {
    value_ = std::max(0.0, value_ - 1.0);
    return *this;
}//前置--

Score Score::operator--(int) {
    Score old = *this;
    --(*this);
    return old;
}//后置--

Score& Score::operator+=(double delta) {
    setValue(value_ + delta);//内部调用checkrange检测异常
    return *this;
}//动态加减分

bool Score::operator==(const Score& other) const {
    return studentId_ == other.studentId_ && courseId_ == other.courseId_;
}//判断是否是同一成绩的前置条件：学号和科目相同

bool Score::operator<(const Score& other) const {
    if (value_ != other.value_) {
        return value_ < other.value_;
    }
    if (studentId_ != other.studentId_) {
        return studentId_ < other.studentId_;
    }//分数相同时比较学号
    return courseId_ < other.courseId_;
}//分数排序

Score::operator double() const {
    return value_;
}//把分数转换成double类型方便计算平均分，头文件声明explicit强制显式转换
//把自定义对象写入流
std::ostream& operator<<(std::ostream& os, const Score& score) {
    const auto flags = os.flags();//备份当前流的原始格式
    const auto precision = os.precision();

    os << score.studentId_ << ' ' << score.courseId_ << ' '
       << std::fixed << std::setprecision(1) << score.value_;//控制好浮点数显示格式和精度

    os.flags(flags);
    os.precision(precision);//恢复原始格式
    return os;
}//控制台打印成绩，写日志，等等
//从流中读取数据填充到对象
std::istream& operator>>(std::istream& is, Score& score) {
    std::string studentId;
    std::string courseId;
    double value = 0.0;

    if (!(is >> studentId >> courseId >> value)) {
        return is;   
    }

    try {
        score = Score(studentId, courseId, value);
    } catch (const SmsException&) {
        is.setstate(std::ios::failbit);//显示标记读取失败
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
        value = std::stod(parts[2]);//stod：字符串转化成double
    } catch (const std::exception&) {
        throw SmsException("成绩记录的分数字段非法：" + line);
    }

    return Score(parts[0], parts[1], value);
}

} // namespace sms
