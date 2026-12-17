#pragma once

#include <string>
#include <vector>

namespace sms {

// 将表格渲染为按 VS Code 默认等宽字体对齐的文本行。
// 对齐方法：同一列每个单元格都补齐到相同的“宽字符个数 + 窄字符个数”，
// 因此不依赖中英文字体的具体宽度比例（VS Code 中约 1.8:1，终端/新宋体为 2:1）。
// rows 为空时返回空 vector；headers 为空时不输出表头。
std::vector<std::string> formatTable(
    const std::vector<std::string>& headers,
    const std::vector<std::vector<std::string>>& rows);

} // namespace sms
