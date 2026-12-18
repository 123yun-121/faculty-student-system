#include "sms/GradeRule.h"

#include <algorithm>  // std::stable_sort
#include <cstddef>    // std::size_t

namespace sms {

// 将百分制分数换算为 4.0 制绩点。
// 从高到低依次判断区间，命中后立即返回；各档都包含下界分。
double GradeRule::toGpa(double score) {
    if (score >= 90) return 4.0;  // [90, 100] -> 4.0
    if (score >= 80) return 3.0;  // [80, 90)  -> 3.0
    if (score >= 70) return 2.0;  // [70, 80)  -> 2.0
    if (score >= 60) return 1.0;  // [60, 70)  -> 1.0
    return 0.0;                   // [0, 60)   -> 0.0
}

// 按分数从高到低计算名次，返回的名次与 values 的下标一一对应。
// 采用标准竞赛排名：同分同名次，后续名次跳过并列占用的位置。
std::vector<int> GradeRule::rankOf(const std::vector<double>& values) {
    // order 保存的是原始下标，而不是分数；排序 order 不会改动调用方的 values。
    std::vector<std::size_t> order(values.size());
    // 初始化下标序列：order = {0, 1, 2, ..., values.size() - 1}。
    for (std::size_t i = 0; i < values.size(); ++i) {
        order[i] = i;
    }
    // 按下标对应的分数降序排序；稳定的排序可让同分元素保持原来的相对顺序。
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return values[a] > values[b];  // 分数较高的下标排在前面
    });

    // result[cur] 保存原始下标 cur 对应的名次，先全部置 0。
    std::vector<int> result(values.size(), 0);
    // pos 是降序排序后的位置（从 0 开始），cur 是该位置对应的原始下标。
    for (std::size_t pos = 0; pos < order.size(); ++pos) {
        std::size_t cur = order[pos];
        // 降序排列后同分元素必然相邻；pos > 0 保证可以安全访问前一个位置。
        // 当前分数与前一个位置的分数相等时，说明两人并列。
        if (pos > 0 && values[cur] == values[order[pos - 1]]) {
            result[cur] = result[order[pos - 1]];   // 并列同名次，沿用前一位的名次
        } else {
            // 没有并列时，名次等于排序位置加 1（例如 pos=0 是第 1 名）。
            // 非并列仍按真实的 pos 计算，所以并列后会跳号，例如 1、1、3。
            result[cur] = static_cast<int>(pos) + 1;
        }
    }
    return result;  // 按原始顺序返回每个人的名次
}

} // namespace sms
