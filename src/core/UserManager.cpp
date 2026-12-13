#include "sms/UserManager.h"

#include <algorithm>
#include <utility>

#include "sms/FileManager.h"
#include "sms/LogManager.h"

namespace sms {

namespace {

User* findUser(const std::vector<std::unique_ptr<User>>& users,
               const std::string& account) {
    for (const auto& user : users) {
        if (user->getAccount() == account) {
            return user.get();
        }
    }
    return nullptr;
}

// 登录失败也要写日志，但日志写失败不能盖掉真正的认证错误
void logLoginFailure(const std::string& account,
                     const std::string& roleName,
                     const std::string& detail) {
    try {
        LogManager::instance().record(account, roleName, "登录失败", detail);
    } catch (...) {
        // 忽略日志异常，保留“账号不存在 / 密码错误”等原始提示
    }
}

} // namespace

UserManager::UserManager(std::string userFile)
    : userFile_(std::move(userFile)) {
    load();
}

User* UserManager::login(const std::string& account,
                         const std::string& rawPassword) {
    User* user = findUser(users_, account);
    if (user == nullptr) {
        logLoginFailure(account, "未知", "账号不存在");
        throw SmsException("账号不存在");
    }
    if (!user->isEnabled()) {
        logLoginFailure(account, user->roleName(), "账号被禁用");
        throw SmsException("账号已被禁用");
    }
    if (!user->checkPassword(rawPassword)) {
        logLoginFailure(account, user->roleName(), "密码错误");
        throw SmsException("密码错误");
    }
    return user;   // 非拥有指针；登录日志由 LoginSession 记录
}

bool UserManager::addUser(std::unique_ptr<User> user) {
    if (user == nullptr || findUser(users_, user->getAccount()) != nullptr) {
        return false;
    }

    const std::string account = user->getAccount();
    const std::string roleName = user->roleName();
    users_.push_back(std::move(user));
    save();
    LogManager::instance().record(account, roleName, "新增账号");
    return true;
}

bool UserManager::deleteUser(const std::string& account) {
    User* user = findUser(users_, account);
    if (user == nullptr) {
        return false;
    }

    const std::string roleName = user->roleName();
    users_.erase(std::remove_if(users_.begin(), users_.end(),
                                [&account](const std::unique_ptr<User>& item) {
                                    return item->getAccount() == account;
                                }),
                 users_.end());
    save();
    LogManager::instance().record(account, roleName, "删除账号");
    return true;
}

bool UserManager::resetPassword(const std::string& account,
                                const std::string& newRawPassword) {
    User* user = findUser(users_, account);
    if (user == nullptr) {
        return false;
    }

    user->changePassword(newRawPassword);
    save();
    LogManager::instance().record(account, user->roleName(), "重置密码");
    return true;
}

bool UserManager::setEnabled(const std::string& account, bool enabled) {
    User* user = findUser(users_, account);
    if (user == nullptr) {
        return false;
    }

    user->setEnabled(enabled);
    save();
    LogManager::instance().record(account, user->roleName(),
                                  enabled ? "启用账号" : "禁用账号");
    return true;
}

void UserManager::load() {
    // 先解析到临时容器，成功后再替换；解析失败时保留原数据
    std::vector<std::unique_ptr<User>> loaded;
    for (const auto& line : FileManager::readLines(userFile_)) {
        if (line.empty()) {
            continue;
        }

        auto user = User::deserialize(line);
        if (findUser(loaded, user->getAccount()) != nullptr) {
            throw SmsException("users.txt 中存在重复账号：" + user->getAccount());
        }
        loaded.push_back(std::move(user));
    }
    users_.swap(loaded);
}

void UserManager::save() const {
    std::vector<std::string> lines;
    lines.reserve(users_.size());
    for (const auto& user : users_) {
        lines.push_back(user->serialize());
    }
    FileManager::writeLines(userFile_, lines);
}

} // namespace sms
