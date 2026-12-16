#pragma once

#include <vector>

namespace sms {

// 全系统统一的成绩规则：绩点换算 + 排名算法
// 学生端 / 教师端共用同一套口径，避免各端各写一份导致结果不一致。
// 规则来源：组长 2026-12-16 群内确认。
class GradeRule {
public:
    // 绩点换算（4.0 制四段）：
    // 90-100→4.0，80-89→3.0，70-79→2.0，60-69→1.0，<60→0
    static double toGpa(double score);

    // 标准竞赛排名：分数高者靠前，同分同名次（1,2,2,4）
    // 参数 values 与返回下标一一对应；缺考请调用方先补 0。
    static std::vector<int> rankOf(const std::vector<double>& values);
};

} // namespace sms
