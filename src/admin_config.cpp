#include "admin_config.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

std::string getAdminConfigPath() {
    fs::create_directories("admin");
    return "admin/admin_config.txt";
}

AdminCredentials loadAdminCredentials() {
    const std::string path = getAdminConfigPath();
    std::ifstream in(path);

    AdminCredentials creds;
    if (in.is_open()) {
        std::getline(in, creds.adminId);
        std::getline(in, creds.password);
        if (!creds.adminId.empty() && !creds.password.empty()) {
            return creds;
        }
    }

    creds.adminId = "admin";
    creds.password = "imdb123";

    std::ofstream out(path);
    if (out.is_open()) {
        out << creds.adminId << '\n' << creds.password << '\n';
    }
    return creds;
}

bool verifyAdminLogin(const std::string& adminId, const std::string& password) {
    AdminCredentials creds = loadAdminCredentials();
    return adminId == creds.adminId && password == creds.password;
}
