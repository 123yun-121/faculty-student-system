#pragma once

#include <string>

#include "sms/Teacher.h"

namespace sms {

// 批量导入服务：按“学号|课程号|分数”逐行导入成绩
class ImportService {
public:
    explicit ImportService(std::string dataDir = "data");

    // 返回成功导入条数；格式错误、越界、非本班、课程不存在都会抛 SmsException
    int importScoresFromTxt(const Teacher& teacher,
                            const std::string& filePath);

private:
    std::string path(const std::string& file) const;
    bool isStudentInManagedClass(const Teacher& teacher,
                                 const std::string& studentId) const;
    bool courseExists(const std::string& courseId) const;

    std::string dataDir_;
};

} // namespace sms