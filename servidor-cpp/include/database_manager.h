#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <string>
#include <vector>
#include <memory>
#include <sqlite3.h>

#include "domain_objects.h"

namespace Robot3DF {

class DatabaseManager {
private:
    sqlite3* db_;
    std::string db_filename_;
    bool connected_;
    
public:
    explicit DatabaseManager(const std::string& db_filename = "robot3df.db");
    ~DatabaseManager();
    
    // Conexión
    bool connect();
    void disconnect();
    bool isConnected() const { return connected_; }
    
    // Inicialización de tablas
    bool initializeTables();
    
    // Usuarios
    bool createUser(const User& user);
    bool updateUser(const User& user);
    bool deleteUser(const std::string& username);
    bool getUserByUsername(const std::string& username, User& user);
    std::vector<User> getAllUsers();
    bool userExists(const std::string& username);
    
    // Archivos G-Code
    bool saveGCodeFile(const GCodeFile& file);
    bool getGCodeFile(const std::string& filename, const std::string& owner_id, GCodeFile& file);
    std::vector<GCodeFile> getGCodeFilesByOwner(const std::string& owner_id);
    std::vector<GCodeFile> getAllGCodeFiles(); // Solo para admin
    bool deleteGCodeFile(const std::string& filename, const std::string& owner_id);
    
    // Logs de actividad (opcional, también se puede usar solo CSV)
    bool saveLogEntry(const LogEntry& entry);
    std::vector<LogEntry> getLogEntries(size_t limit = 100);
    std::vector<LogEntry> getLogEntriesByUser(const std::string& user_id, size_t limit = 100);
    
    // Utilidades
    bool executeQuery(const std::string& query);
    std::string getLastError() const;
    
private:
    bool createUsersTable();
    bool createGCodeFilesTable();
    bool createLogsTable();
    
    // Helpers para SQLite
    std::string escapeString(const std::string& str) const;
    User rowToUser(sqlite3_stmt* stmt) const;
    GCodeFile rowToGCodeFile(sqlite3_stmt* stmt) const;
    LogEntry rowToLogEntry(sqlite3_stmt* stmt) const;
    
    // Inicialización de datos por defecto
    bool createDefaultUsers();
};

} // namespace Robot3DF

#endif // DATABASE_MANAGER_H