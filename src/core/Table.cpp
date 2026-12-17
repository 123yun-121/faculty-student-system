#include "sms/Table.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace sms {
namespace {

struct CellWidth {
    std::size_t wide = 0;    // 中文/全角字符数
    std::size_t narrow = 0;  // ASCII/半角字符数
};

// 判断码点是否按全角（2 列）显示
bool isWideCodepoint(std::uint32_t cp) {
    return (cp >= 0x1100 && cp <= 0x115F) ||          // Hangul Jamo
           (cp >= 0x2E80 && cp <= 0xA4CF && cp != 0x303F) ||  // CJK 及标点
           (cp >= 0xAC00 && cp <= 0xD7A3) ||          // Hangul 音节
           (cp >= 0xF900 && cp <= 0xFAFF) ||          // CJK 兼容表意文字
           (cp >= 0xFE10 && cp <= 0xFE19) ||          // 竖排标点
           (cp >= 0xFE30 && cp <= 0xFE6F) ||          // CJK 兼容形式
           (cp >= 0xFF00 && cp <= 0xFF60) ||          // 全角 ASCII
           (cp >= 0xFFE0 && cp <= 0xFFE6) ||          // 全角符号
           (cp >= 0x1F300 && cp <= 0x1FAFF) ||        // Emoji
           (cp >= 0x20000 && cp <= 0x3FFFD);          // CJK 扩展区
}

std::uint32_t decodeUtf8(const std::string& s, std::size_t& i) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        ++i;
        return c;
    }

    std::size_t len = 1;
    std::uint32_t cp = 0;
    if ((c & 0xE0) == 0xC0) {
        len = 2;
        cp = c & 0x1F;
    } else if ((c & 0xF0) == 0xE0) {
        len = 3;
        cp = c & 0x0F;
    } else if ((c & 0xF8) == 0xF0) {
        len = 4;
        cp = c & 0x07;
    } else {
        ++i;
        return 0xFFFD;
    }

    if (i + len > s.size()) {
        ++i;
        return 0xFFFD;
    }
    for (std::size_t k = 1; k < len; ++k) {
        const unsigned char b = static_cast<unsigned char>(s[i + k]);
        if ((b & 0xC0) != 0x80) {
            ++i;
            return 0xFFFD;
        }
        cp = (cp << 6) | (b & 0x3F);
    }
    i += len;
    return cp;
}

CellWidth measureCell(const std::string& s) {
    CellWidth w;
    for (std::size_t i = 0; i < s.size();) {
        const std::uint32_t cp = decodeUtf8(s, i);
        if (isWideCodepoint(cp)) {
            ++w.wide;
        } else {
            ++w.narrow;
        }
    }
    return w;
}

// 补齐到相同的 wide 数和 narrow 数；宽字符用全角空格 U+3000，窄字符用普通空格
std::string padCell(const std::string& s, std::size_t maxWide,
                    std::size_t maxNarrow) {
    const CellWidth w = measureCell(s);
    std::string out = s;
    if (w.narrow < maxNarrow) {
        out.append(maxNarrow - w.narrow, ' ');
    }
    const char fullWidthSpace[] = "\xE3\x80\x80";
    for (std::size_t k = w.wide; k < maxWide; ++k) {
        out += fullWidthSpace;
    }
    return out;
}

} // namespace

std::vector<std::string> formatTable(
    const std::vector<std::string>& headers,
    const std::vector<std::vector<std::string>>& rows) {
    if (rows.empty()) {
        return {};
    }

    std::size_t cols = headers.size();
    for (const auto& row : rows) {
        cols = std::max(cols, row.size());
    }
    if (cols == 0) {
        return {};
    }

    std::vector<std::size_t> maxWide(cols, 0);
    std::vector<std::size_t> maxNarrow(cols, 0);
    auto measureRow = [&](const std::vector<std::string>& row) {
        for (std::size_t c = 0; c < cols; ++c) {
            const std::string cell = c < row.size() ? row[c] : "";
            const CellWidth w = measureCell(cell);
            maxWide[c] = std::max(maxWide[c], w.wide);
            maxNarrow[c] = std::max(maxNarrow[c], w.narrow);
        }
    };

    if (!headers.empty()) {
        measureRow(headers);
    }
    for (const auto& row : rows) {
        measureRow(row);
    }

    auto renderRow = [&](const std::vector<std::string>& row) {
        std::string line;
        for (std::size_t c = 0; c < cols; ++c) {
            if (c > 0) {
                line += " | ";
            }
            std::string cell = c < row.size() ? row[c] : "";
            if (c + 1 < cols) {
                cell = padCell(cell, maxWide[c], maxNarrow[c]);
            }
            line += cell;
        }
        return line;
    };

    std::vector<std::string> out;
    if (!headers.empty()) {
        out.push_back(renderRow(headers));
    }
    for (const auto& row : rows) {
        out.push_back(renderRow(row));
    }
    return out;
}

} // namespace sms
