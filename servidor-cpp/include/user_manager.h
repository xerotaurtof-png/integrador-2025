#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include <memory>
#include <map>
#include <vector>
#include <mutex>
#include <string>

#include "domain_objects.h"
#include "database_manager.h"

namespace Robot3DF {

class UserManager {
private:
    std::shared_ptr<DatabaseManager> db_manager_;
    
    // Sesiones activas
    std::map<std::string, UserSession> active_sessions_;
    std::mutex sessions_mutex_;
    
    // Configuración
    std::chrono::minutes session_duration_{120}; // 2 horas por defecto
    size_t max_sessions_per_user_ = 5;
    
public:
    explicit UserManager(std::shared_ptr<DatabaseManager> db_manager);
    ~UserManager() = default;
    
    // Inicialización
    bool initialize();
    
    // Autenticación
    std::string authenticate(const std::string& username, const std::string& password, 
                           const std::string& client_ip);
    bool validateSession(const std::string& token, std::string& user_id);
    bool logout(const std::string& token);
    
    // Gestión de usuarios
    bool createUser(const std::string& username, const std::string& password, 
                   UserPrivileges privileges = UserPrivileges::USER);
    bool updateUser(const std::string& username, const std::string& new_password);
    bool deleteUser(const std::string& username);
    bool userExists(const std::string& username);
    
    // Información de usuarios
    std::vector<User> getAllUsers();
    bool getUserInfo(const std::string& username, User& user);
    bool isUserAdmin(const std::string& user_id);
    
    // Sesiones
    std::vector<UserSession> getActiveSessions();
    std::vector<UserSession> getUserSessions(const std::string& user_id);
    bool terminateSession(const std::string& token);
    bool terminateAllUserSessions(const std::string& user_id);
    
    // Configuración
    void setSessionDuration(std::chrono::minutes duration);
    void setMaxSessionsPerUser(size_t max_sessions);
    
    // Limpieza automática
    void cleanupExpiredSessions();
    
private:
    std::string hashPassword(const std::string& password) const;
    bool verifyPassword(const std::string& password, const std::string& hash) const;
    std::string generateSessionToken(const std::string& username) const;
    
    // Validaciones
    bool validateUsername(const std::string& username) const;
    bool validatePassword(const std::string& password) const;
    
    // Limites de seguridad
    bool checkRateLimit(const std::string& client_ip);
    void updateLastLogin(const std::string& username, const std::string& client_ip);
};

} // namespace Robot3DF

#endif // USER_MANAGER_H