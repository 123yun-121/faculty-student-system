#pragma once

#include <iosfwd>
#include <string>

namespace sms {

// 成绩实体：studentId|courseId|value
class Score {
public:
    Score() = default;
    Score(std::string studentId, std::string courseId, double value);

    const std::string& getStudentId() const { return studentId_; }
    const std::string& getCourseId() const { return courseId_; }
    // 兼容旧接口：现在返回课程号
    const std::string& getSubject() const { return courseId_; }
    double getValue() const { return value_; }
    void setValue(double value);   // 校验 0—100，越界抛 SmsException

    // 前置 ++：加 1 分，100 封顶，返回自身引用
    Score& operator++();
    // 后置 ++：返回加之前的旧值
    Score operator++(int);

    // 前置 --：减 1 分，0 封底
    Score& operator--();
    Score operator--(int);

    Score& operator+=(double delta);   // 调分，越界抛 SmsException

    bool operator==(const Score& other) const;  // 学号 + 课程号相同
    bool operator<(const Score& other) const;   // 先比分数，再比学号（稳定排序）
    explicit operator double() const;           // 统计总分/平均分

    friend std::ostream& operator<<(std::ostream& os, const Score& score);
    friend std::istream& operator>>(std::istream& is, Score& score);

    std::string serialize() const;
    static Score deserialize(const std::string& line);

private:
    static void checkRange(double value);

    std::string studentId_;
    std::string courseId_;
    double value_{0.0};
};

} // namespace sms
