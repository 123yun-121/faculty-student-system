#include "sms/StudentService.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/GradeRule.h"
#include "sms/LogManager.h"
#include "sms/Score.h"
#include "sms/Student.h"
#include "sms/StudentRecord.h"
#include "sms/Subject.h"
#include "sms/User.h"
#include "sms/UserManager.h"
#include "sms/common.h"

namespace sms {
namespace {

std::string formatScore(double value) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value;
    return oss.str();
}

// 显示宽度：UTF-8 中文按 2 列、ASCII 按 1 列，用于导出报表的列对齐
std::size_t displayWidth(const std::string& s) {
    std::size_t width = 0;
    for (std::size_t i = 0; i < s.size(); ) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {                    // ASCII
            ++width;
            ++i;
        } else if ((c & 0xE0) == 0xC0) {   // 2 字节 UTF-8
            width += 2;
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {   // 3 字节 UTF-8（中文）
            width += 2;
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {   // 4 字节 UTF-8
            width += 2;
            i += 4;
        } else {
            ++width;
            ++i;
        }
    }
    return width;
}

// 右补空格到目标显示宽度（列对齐用）
std::string padCell(const std::string& s, std::size_t targetWidth) {
    const std::size_t w = displayWidth(s);
    return w >= targetWidth ? s : s + std::string(targetWidth - w, ' ');
}

// 课程号 -> 课程名；查不到就原样返回课程号
std::string courseName(const std::vector<Subject>& subjects,
                       const std::string& courseId) {
    for (const auto& s : subjects) {
        if (s.getCourseId() == courseId) {
            return s.getName();
        }
    }
    return courseId;
}

// 班级成员学号（含本人），按组长要求以学号升序排列；未分班时只含自己
std::vector<std::string> classmatesOf(const std::vector<ClassInfo>& classes,
                                      const std::string& studentId) {
    for (const auto& c : classes) {
        const auto& members = c.getStudents();
        if (std::find(members.begin(), members.end(), studentId) != members.end()) {
            std::vector<std::string> result = members;
            std::sort(result.begin(), result.end());
            return result;
        }
    }
    return {studentId};
}

// 单个学生的成绩汇总：总分、平均分、平均绩点（各门课绩点的算术平均）
struct ScoreSummary {
    double total = 0.0;
    double average = 0.0;
    double avgGpa = 0.0;
    int count = 0;
};

ScoreSummary summarize(const std::vector<Score>& scores,
                       const std::string& studentId) {
    ScoreSummary s;
    for (const auto& sc : scores) {
        if (sc.getStudentId() != studentId) {
            continue;
        }
        s.total += sc.getValue();
        s.avgGpa += GradeRule::toGpa(sc.getValue());
        ++s.count;
    }
    if (s.count > 0) {
        s.average = s.total / s.count;
        s.avgGpa /= s.count;
    }
    return s;
}

// 班级内总分/平均分名次（同分并列 1,2,2,4），与 classmates 下标一一对齐
struct RankPair {
    int total = 1;
    int average = 1;
};

std::vector<RankPair> classRanks(const std::vector<Score>& scores,
                                 const std::vector<std::string>& classmates) {
    std::vector<double> totals;
    std::vector<double> averages;
    for (const auto& mate : classmates) {
        const ScoreSummary s = summarize(scores, mate);
        totals.push_back(s.total);
        averages.push_back(s.average);
    }
    const std::vector<int> totalRank = GradeRule::rankOf(totals);
    const std::vector<int> avgRank = GradeRule::rankOf(averages);
    std::vector<RankPair> result;
    for (std::size_t i = 0; i < classmates.size(); ++i) {
        result.push_back({totalRank[i], avgRank[i]});
    }
    return result;
}

std::vector<Subject> loadSubjects(const std::string& dataDir) {
    return FileManager::loadAll<Subject>(dataDir + "/subjects.txt");
}

std::vector<Score> loadScores(const std::string& dataDir) {
    return FileManager::loadAll<Score>(dataDir + "/scores.txt");
}

std::vector<ClassInfo> loadClasses(const std::string& dataDir) {
    return FileManager::loadAll<ClassInfo>(dataDir + "/classes.txt");
}

std::vector<StudentRecord> loadStudentRecords(const std::string& dataDir) {
    return FileManager::loadAll<StudentRecord>(dataDir + "/students.txt");
}

// 找到某学生所在班级名；不在任何班级时返回空串
std::string classNameOf(const std::vector<ClassInfo>& classes,
                        const std::string& studentId) {
    for (const auto& c : classes) {
        const auto& members = c.getStudents();
        if (std::find(members.begin(), members.end(), studentId) != members.end()) {
            return c.getName();
        }
    }
    return "";
}

} // namespace

StudentService::StudentService(UserManager& users, std::string dataDir,
                               std::string exportDir)
    : users_(users),
      dataDir_(std::move(dataDir)),
      exportDir_(std::move(exportDir)) {}

std::string StudentService::studentIdOf(const User& student) {
    // 从 users.txt 登录得到的对象只有账号信息，业务字段为空；
    // students.txt / scores.txt 均以 account 作为学号关联（示例数据里两者相同）。
    return student.getAccount();
}

std::vector<std::string> StudentService::getInfo(const User& student) const {
    requireRole(student, Role::STUDENT);

    const std::string sid = studentIdOf(student);
    const std::string className = classNameOf(loadClasses(dataDir_), sid);

    // 业务资料在 students.txt（StudentRecord），不在登录对象里
    bool found = false;
    StudentRecord record;
    for (const auto& r : loadStudentRecords(dataDir_)) {
        if (r.studentId == sid) {
            record = r;
            found = true;
            break;
        }
    }
    if (!found) {
        throw SmsException("未找到学生资料：" + sid);
    }

    std::vector<std::string> result;
    result.push_back("学号    : " + record.studentId);
    result.push_back("姓名    : " + record.name);
    result.push_back("性别    : " + record.gender);
    result.push_back("年级    : " + record.grade);
    result.push_back("班级    : " + className);
    result.push_back("联系方式: " + record.phone);

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查看个人信息");
    return result;
}

std::vector<std::string> StudentService::getScores(const User& student,
                                                   const std::string& courseId) const {
    requireRole(student, Role::STUDENT);
    const std::string sid = studentIdOf(student);
    const auto subjects = loadSubjects(dataDir_);

    std::vector<std::string> result;
    double total = 0.0;
    int count = 0;
    for (const auto& score : loadScores(dataDir_)) {
        if (score.getStudentId() != sid) {
            continue;
        }
        if (!courseId.empty() && score.getCourseId() != courseId) {
            continue;
        }

        result.push_back(score.getCourseId() + " " +
                         courseName(subjects, score.getCourseId()) + " : " +
                         formatScore(score.getValue()));
        total += score.getValue();
        ++count;
    }

    result.push_back("------------------------------");
    result.push_back("总分    : " + formatScore(total));
    result.push_back("平均分  : " + formatScore(count ? total / count : 0.0));
    result.push_back("科目数  : " + std::to_string(count));

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查询成绩", courseId.empty() ? "全部科目" : courseId);
    return result;
}

std::vector<std::string> StudentService::getRank(const User& student) const {
    requireRole(student, Role::STUDENT);
    const std::string sid = studentIdOf(student);

    const auto classes = loadClasses(dataDir_);
    const auto scores = loadScores(dataDir_);
    const auto subjects = loadSubjects(dataDir_);

    // 同班同学（含本人），按学号升序；未分班时只算自己
    const std::vector<std::string> classmates = classmatesOf(classes, sid);
    const std::vector<RankPair> ranks = classRanks(scores, classmates);

    auto myIndex = [&]() -> std::size_t {
        for (std::size_t i = 0; i < classmates.size(); ++i) {
            if (classmates[i] == sid) {
                return i;
            }
        }
        return 0;
    };
    const std::size_t self = myIndex();
    const ScoreSummary mine = summarize(scores, sid);

    std::vector<std::string> result;
    result.push_back("班级排名（共 " + std::to_string(classmates.size()) + " 人）");
    result.push_back("总分排名  : 第 " + std::to_string(ranks[self].total) + " 名");
    result.push_back("平均分排名: 第 " + std::to_string(ranks[self].average) + " 名");
    result.push_back("平均绩点  : " + formatScore(mine.avgGpa));
    result.push_back("------------------------------");
    result.push_back("单科排名（班级内）:");

    for (const auto& subject : subjects) {
        const std::string& cid = subject.getCourseId();
        std::vector<double> values;   // 与 classmates 一一对齐；缺考按 0 计
        for (const auto& mate : classmates) {
            double value = 0.0;
            for (const auto& sc : scores) {
                if (sc.getStudentId() == mate && sc.getCourseId() == cid) {
                    value = sc.getValue();
                    break;
                }
            }
            values.push_back(value);
        }
        const std::vector<int> ranks = GradeRule::rankOf(values);
        result.push_back(subject.getName() + " : 第 " + std::to_string(ranks[self]) +
                         " 名 / " + formatScore(values[self]) + " 分");
    }

    // 全班排名一览：按学号升序，同分并列名次（组长 12-16 确认）
    result.push_back("------------------------------");
    result.push_back("全班排名一览（按学号）:");
    for (std::size_t i = 0; i < classmates.size(); ++i) {
        const ScoreSummary s = summarize(scores, classmates[i]);
        result.push_back(classmates[i] +
                         " 总分 " + formatScore(s.total) + "(第 " +
                         std::to_string(ranks[i].total) + " 名) 均分 " +
                         formatScore(s.average) + "(第 " +
                         std::to_string(ranks[i].average) + " 名)");
    }

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查看排名");
    return result;
}

std::string StudentService::exportReport(const User& student,
                                         const std::string& courseId) const {
    requireRole(student, Role::STUDENT);
    const std::string sid = studentIdOf(student);
    const auto subjects = loadSubjects(dataDir_);
    const auto scores = loadScores(dataDir_);
    const auto classes = loadClasses(dataDir_);
    const std::string className = classNameOf(classes, sid);

    // 姓名在 students.txt 里，登录对象上为空
    std::string name;
    for (const auto& r : loadStudentRecords(dataDir_)) {
        if (r.studentId == sid) {
            name = r.name;
            break;
        }
    }

    // 班级名次（按组长 12-16 确认：班级内、同分并列）
    // 组长 12-16 追加意见：单科导出时汇总行排名须按该科算，不能沿用全科名次
    const std::vector<std::string> classmates = classmatesOf(classes, sid);
    std::size_t self = 0;
    for (std::size_t i = 0; i < classmates.size(); ++i) {
        if (classmates[i] == sid) {
            self = i;
            break;
        }
    }

    int rankTotal = 1;
    int rankAverage = 1;
    if (courseId.empty()) {
        // 全科导出：总分 / 平均分名次
        const std::vector<RankPair> ranks = classRanks(scores, classmates);
        rankTotal = ranks[self].total;
        rankAverage = ranks[self].average;
    } else {
        // 单科导出：只比较同学们这一科的成绩，缺考按 0 计
        // 单科仅一门，总分名次与平均分名次相同，均为该科名次
        std::vector<double> values;
        values.reserve(classmates.size());
        for (const auto& mate : classmates) {
            double value = 0.0;
            for (const auto& sc : scores) {
                if (sc.getStudentId() == mate && sc.getCourseId() == courseId) {
                    value = sc.getValue();
                    break;
                }
            }
            values.push_back(value);
        }
        const std::vector<int> one = GradeRule::rankOf(values);
        rankTotal = one[self];
        rankAverage = one[self];
    }

    // 按课程号升序输出，保证顺序稳定（组长要求按学号顺序，这里同一学号按课程号排序）
    std::vector<Score> mine;
    for (const auto& sc : scores) {
        if (sc.getStudentId() != sid) {
            continue;
        }
        if (!courseId.empty() && sc.getCourseId() != courseId) {
            continue;
        }
        mine.push_back(sc);
    }
    std::sort(mine.begin(), mine.end(), [](const Score& a, const Score& b) {
        return a.getCourseId() < b.getCourseId();
    });

    // 把一组二维单元格渲染为带完整竖线边框的表格。
    // 标题行与数据行共用同一套列宽；每一列都写成 " 内容 |"，
    // 行首再补一个 |，这样同一列左右两侧的竖线落在同一竖直线上。
    auto renderTable = [](const std::vector<std::vector<std::string>>& data,
                          char border) {
        const std::size_t cols = data.empty() ? 0 : data[0].size();
        std::vector<std::size_t> widths(cols, 0);
        for (const auto& row : data) {
            for (std::size_t c = 0; c < cols; ++c) {
                widths[c] = std::max(widths[c], displayWidth(row[c]));
            }
        }
        // 表格总宽度（按显示宽度）：首竖线 + 每列(空格+内容+空格+竖线)
        std::size_t total = 1;
        for (std::size_t c = 0; c < cols; ++c) {
            total += widths[c] + 3;
        }
        std::vector<std::string> out;
        out.push_back(std::string(total, border));
        for (const auto& row : data) {
            std::string line = "|";
            for (std::size_t c = 0; c < cols; ++c) {
                line += " " + padCell(row[c], widths[c]) + " |";
            }
            out.push_back(line);
        }
        out.push_back(std::string(total, border));
        return out;
    };

    double total = 0.0;
    double gpaSum = 0.0;
    // 组长 12-16 确认字段顺序：学号|姓名|班级|课程号|课程名|分数|绩点
    std::vector<std::vector<std::string>> detail;
    detail.push_back({"学号", "姓名", "班级", "课程号", "课程名", "分数", "绩点"});
    for (const auto& sc : mine) {
        const double gpa = GradeRule::toGpa(sc.getValue());
        detail.push_back({sid, name, className, sc.getCourseId(),
                          courseName(subjects, sc.getCourseId()),
                          formatScore(sc.getValue()), formatScore(gpa)});
        total += sc.getValue();
        gpaSum += gpa;
    }

    const int count = static_cast<int>(mine.size());
    const double average = count ? total / count : 0.0;
    const double avgGpa = count ? gpaSum / count : 0.0;
    // 汇总行：总分|平均分|平均绩点|班级总分排名|班级平均分排名
    std::vector<std::vector<std::string>> summary;
    summary.push_back({"总分", "平均分", "平均绩点", "班级总分排名", "班级平均分排名"});
    summary.push_back({formatScore(total), formatScore(average), formatScore(avgGpa),
                       std::to_string(rankTotal), std::to_string(rankAverage)});

    std::vector<std::string> lines;
    lines.push_back("个人成绩报表");
    for (const auto& line : renderTable(detail, '=')) {
        lines.push_back(line);
    }
    for (const auto& line : renderTable(summary, '-')) {
        lines.push_back(line);
    }

    std::filesystem::create_directories(exportDir_);
    const std::string file = exportDir_ + "/report_" + sid +
                             (courseId.empty() ? "" : "_" + courseId) + ".txt";
    FileManager::writeLines(file, lines);

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "导出成绩报表", file);
    return file;
}

bool StudentService::changePassword(User& student, const std::string& oldPwd,
                                    const std::string& newPwd) {
    requireRole(student, Role::STUDENT);
    if (!student.checkPassword(oldPwd)) {
        throw SmsException("原密码错误");
    }
    if (newPwd.empty()) {
        throw SmsException("新密码不能为空");
    }

    student.changePassword(newPwd);
    users_.save();
    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "修改密码");
    return true;
}

std::vector<std::string> StudentService::getLoginRecords(const User& student) const {
    requireRole(student, Role::STUDENT);

    std::vector<std::string> result;
    for (const auto& line : LogManager::instance().query(student.getAccount())) {
        // 行格式：时间|账号|角色|操作|详情
        std::stringstream ss(line);
        std::string token;
        std::vector<std::string> parts;
        while (std::getline(ss, token, '|')) {
            parts.push_back(token);
        }
        if (parts.size() >= 4 && (parts[3] == "登录" || parts[3] == "登出")) {
            result.push_back(line);
        }
    }

    LogManager::instance().record(student.getAccount(), student.roleName(),
                                  "查看登录记录");
    return result;
}

} // namespace sms
