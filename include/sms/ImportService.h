#pragma once

#include <string>

#include "sms/Teacher.h"

namespace sms {

// 批量导入服务：按“学号|课程号|分数”逐行导入成绩
class ImportService {
public:
    explicit ImportService(std::string dataDir = "data");

    // 返回成功导入条数；
    // 任意行错误都会汇总后抛 SmsException，并且不写入任何数据
    int importScoresFromTxt(const Teacher& teacher,
                            const std::string& filePath);

private:
    std::string path(const std::string& file) const;

    std::string dataDir_;
};

} // namespace sms