#include "sms/Security.h"

#include <cstdint>
#include <iomanip>
#include <sstream>

namespace sms {

std::string Security::hash(const std::string& raw) {
   
    std::uint64_t value = 14695981039346656037ULL;//初始魔数unsigned long long型
    for (unsigned char c : raw) {
        value ^= static_cast<std::uint64_t>(c);//转换成64位整数
        value *= 1099511628211ULL;//64 位 FNV 专用素数
    }//哈希计算：

    std::ostringstream oss;
    oss << std::hex << std::setw(16) << std::setfill('0') << value;
    return oss.str();//格式化输出为 16 位 16 进制十六进制字符串
}//hex:把输出的整数转换成16进制；setw：设定宽度；setfill:指定填充符号

bool Security::verify(const std::string& raw, const std::string& hash) {
    return Security::hash(raw) == hash;
}//密码比较

} // namespace sms
