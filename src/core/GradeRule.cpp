#include "sms/GradeRule.h"

#include <algorithm>
#include <cstddef>

namespace sms {

double GradeRule::toGpa(double score) {
    if (score >= 90) return 4.0;
    if (score >= 80) return 3.0;
    if (score >= 70) return 2.0;
    if (score >= 60) return 1.0;
    return 0.0;
}

std::vector<int> GradeRule::rankOf(const std::vector<double>& values) {
    std::vector<std::size_t> order(values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        order[i] = i;
    }
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return values[a] > values[b];
    });

    std::vector<int> result(values.size(), 0);
    for (std::size_t pos = 0; pos < order.size(); ++pos) {
        std::size_t cur = order[pos];
        if (pos > 0 && values[cur] == values[order[pos - 1]]) {
            result[cur] = result[order[pos - 1]];   // 并列同名次
        } else {
            result[cur] = static_cast<int>(pos) + 1;
        }
    }
    return result;
}

} // namespace sms
