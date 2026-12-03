#pragma once

#include <string>

namespace sms {

// 密码工具：统一哈希入口，任何地方都不保存明文密码
class Security {
public:
    // 教学实现建议用 FNV-1a 64 位，返回 16 位十六进制字符串
    static std::string hash(const std::string& raw);

    // 用明文和已保存的哈希比对
    static bool verify(const std::string& raw, const std::string& hash);
};

} // namespace sms
