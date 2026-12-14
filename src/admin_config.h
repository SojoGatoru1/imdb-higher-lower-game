#ifndef ADMIN_CONFIG_H
#define ADMIN_CONFIG_H

#include <string>

struct AdminCredentials {
    std::string adminId;
    std::string password;
};

std::string getAdminConfigPath();
AdminCredentials loadAdminCredentials();
bool verifyAdminLogin(const std::string& adminId, const std::string& password);

#endif
