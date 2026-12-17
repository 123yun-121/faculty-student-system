#include "sms/ImportService.h"

#include <algorithm>
#include <sstream>
#include <utility>
#include <vector>

#include "sms/ClassInfo.h"
#include "sms/FileManager.h"
#include "sms/LogManager.h"
#include "sms/Score.h"
#include "sms/Subject.h"
#include "sms/common.h"

namespace sms {

namespace {

// 按 '|' 切分一行：学号|课程号|分数
std::vector<std::string> split(const std::string& line, char delim = '|') {
    std::vector<std::string> parts;
    std::string item;
    std::stringstream ss(line);

    while (std::getline(ss, item, delim)) {
        parts.push_back(item);
    }
    return parts;
}

} // namespace

ImportService::ImportService(std::string dataDir)
    : dataDir_(std::move(dataDir)) {}

std::string ImportService::path(const std::string& file) const {
    return dataDir_ + "/" + file;
}

int ImportService::importScoresFromTxt(const Teacher& teacher,
                                       const std::string& filePath) {
    requireRole(teacher, Role::TEACHER);

    auto lines = FileManager::readLines(filePath);
    if (lines.empty()) {
        throw SmsException("导入文件为空或不存在: " + filePath);
    }

    // 缓存本班学生学号：支持同一教师管理多个班级
    std::vector<std::string> classStudents;
    auto classes = FileManager::loadAll<ClassInfo>(path("classes.txt"));
    for (const auto& c : classes) {
        if (c.getTeacherId() == teacher.getAccount()) {
            const auto& ids = c.getStudents();
            classStudents.insert(classStudents.end(), ids.begin(), ids.end());
        }
    }

    // 缓存所有课程号，避免每行重复读 subjects.txt
    std::vector<std::string> courseIds;
    auto subjects = FileManager::loadAll<Subject>(path("subjects.txt"));
    for (const auto& sub : subjects) {
        courseIds.push_back(sub.getCourseId());
    }

    auto scores = FileManager::loadAll<Score>(path("scores.txt"));
    int imported = 0;
    std::vector<std::string> errors;

    // 逐行校验，收集所有错误行，不遇错即停
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string prefix = "第" + std::to_string(i + 1) + "行：";
        auto fields = split(lines[i]);

        if (fields.size() != 3) {
            errors.push_back(prefix + "格式错误，应为 学号|课程号|分数");
            continue;
        }

        const std::string& sid = fields[0];
        const std::string& cid = fields[1];
        const std::string& valueText = fields[2];

        if (std::find(classStudents.begin(), classStudents.end(), sid) ==
            classStudents.end()) {
            errors.push_back(prefix + "学生不在你所辖班级: " + sid);
            continue;
        }

        if (std::find(courseIds.begin(), courseIds.end(), cid) ==
            courseIds.end()) {
            errors.push_back(prefix + "课程号不存在: " + cid);
            continue;
        }

        double value = 0.0;
        try {
            size_t pos = 0;
            value = std::stod(valueText, &pos);
            if (pos != valueText.size()) {
                errors.push_back(prefix + "分数含有非法字符");
                continue;
            }
        } catch (...) {
            errors.push_back(prefix + "分数不是合法数字");
            continue;
        }

        try {
            // Score 内部校验 0-100
            Score newScore(sid, cid, value);

            bool found = false;
            for (auto& s : scores) {
                if (s.getStudentId() == sid && s.getCourseId() == cid) {
                    s.setValue(value);
                    found = true;
                    break;
                }
            }
            if (!found) {
                scores.push_back(newScore);
            }

            imported++;
        } catch (const SmsException& e) {
            errors.push_back(prefix + e.what());
        }
    }

    // 只要有错误行，整体不写入；最多显示前 10 条，避免刷屏
    if (!errors.empty()) {
        const size_t maxShow = 10;
        std::string msg = "导入失败，共" + std::to_string(errors.size()) +
                          "行错误：";

        const size_t showCount = std::min(errors.size(), maxShow);
        for (size_t i = 0; i < showCount; ++i) {
            msg += "\n" + errors[i];
        }

        if (errors.size() > maxShow) {
            msg += "\n... 还有 " + std::to_string(errors.size() - maxShow) +
                   " 行错误未显示";
        }

        throw SmsException(msg);
    }

    // 全部校验通过后统一写回
    std::vector<std::string> out;
    out.reserve(scores.size());
    for (const auto& s : scores) {
        out.push_back(s.serialize());
    }
    FileManager::writeLines(path("scores.txt"), out);

    LogManager::instance().record(
        teacher.getAccount(),
        teacher.roleName(),
        "批量导入成绩",
        filePath + "，共" + std::to_string(imported) + "条");

    return imported;
}

} // namespace sms