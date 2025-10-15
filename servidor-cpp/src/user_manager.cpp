#include "user_manager.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace Robot3DF {

UserManager::UserManager(std::shared_ptr<DatabaseManager> db_manager) 
    : db_manager_(db_manager) {}

bool UserManager::initialize() {
    std::cout << "[USER_MGR] Inicializando gestor de usuarios..." << std::endl;
    
    // Crear usuarios por defecto si no existen
    if (!userExists("admin")) {
        createUser("admin", "admin", UserPrivileges::ADMIN);
        std::cout << "[USER_MGR] Usuario admin creado" << std::endl;
    }
    
    if (!userExists("user1")) {
        createUser("user1", "user1", UserPrivileges::USER);
        std::cout << "[USER_MGR] Usuario user1 creado" << std::endl;
    }
    
    if (!userExists("operator")) {
        createUser("operator", "operator", UserPrivileges::USER);
        std::cout << "[USER_MGR] Usuario operator creado" << std::endl;
    }
    
    std::cout << "[USER_MGR] Gestor de usuarios inicializado" << std::endl;
    return true;
}

std::string UserManager::authenticate(const std::string& username, const std::string& password, 
                                    const std::string& client_ip) {
    std::cout << "[USER_MGR] Intento de autenticación: " << username << " desde " << client_ip << std::endl;
    
    User user;
    if (!db_manager_->getUserByUsername(username, user)) {
        std::cout << "[USER_MGR] Usuario no encontrado: " << username << std::endl;
        return "";
    }
    
    if (!verifyPassword(password, user.password_hash)) {
        std::cout << "[USER_MGR] Contraseña incorrecta para: " << username << std::endl;
        return "";
    }
    
    // Crear sesión
    UserSession session(user.id, client_ip);
    
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    active_sessions_[session.session_id] = session;
    
    std::cout << "[USER_MGR] Autenticación exitosa: " << username << std::endl;
    return session.session_id;
}

bool UserManager::validateSession(const std::string& token, std::string& user_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    auto it = active_sessions_.find(token);
    if (it == active_sessions_.end()) {
        return false;
    }
    
    if (!it->second.isValid()) {
        active_sessions_.erase(it);
        return false;
    }
    
    user_id = it->second.user_id;
    return true;
}

bool UserManager::logout(const std::string& token) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    auto it = active_sessions_.find(token);
    if (it != active_sessions_.end()) {
        active_sessions_.erase(it);
        return true;
    }
    
    return false;
}

bool UserManager::createUser(const std::string& username, const std::string& password, 
                           UserPrivileges privileges) {
    if (!validateUsername(username) || !validatePassword(password)) {
        return false;
    }
    
    if (userExists(username)) {
        return false;
    }
    
    std::string password_hash = hashPassword(password);
    User user(username, password_hash, privileges);
    
    return db_manager_->createUser(user);
}

bool UserManager::userExists(const std::string& username) {
    User user;
    return db_manager_->getUserByUsername(username, user);
}

bool UserManager::isUserAdmin(const std::string& user_id) {
    User user;
    if (db_manager_->getUserByUsername(user_id, user)) {
        return user.isAdmin();
    }
    return false;
}

std::vector<UserSession> UserManager::getActiveSessions() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    std::vector<UserSession> sessions;
    for (const auto& pair : active_sessions_) {
        if (pair.second.isValid()) {
            sessions.push_back(pair.second);
        }
    }
    
    return sessions;
}

void UserManager::cleanupExpiredSessions() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    
    auto it = active_sessions_.begin();
    while (it != active_sessions_.end()) {
        if (!it->second.isValid()) {
            it = active_sessions_.erase(it);
        } else {
            ++it;
        }
    }
}

std::string UserManager::hashPassword(const std::string& password) const {
    // Implementación simple para el prototipo (NO usar en producción)
    std::hash<std::string> hasher;
    return std::to_string(hasher(password + "salt_robot3df"));
}

bool UserManager::verifyPassword(const std::string& password, const std::string& hash) const {
    return hashPassword(password) == hash;
}

bool UserManager::validateUsername(const std::string& username) const {
    return !username.empty() && username.length() >= 3 && username.length() <= 50;
}

bool UserManager::validatePassword(const std::string& password) const {
    return !password.empty() && password.length() >= 3;
}

} // namespace Robot3DF