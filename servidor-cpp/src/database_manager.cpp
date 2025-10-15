#include "database_manager.h"
#include <iostream>
#include <cstring>

namespace Robot3DF {

DatabaseManager::DatabaseManager(const std::string& db_filename) 
    : db_(nullptr), db_filename_(db_filename), connected_(false) {}

DatabaseManager::~DatabaseManager() {
    disconnect();
}

bool DatabaseManager::connect() {
    if (connected_) {
        return true;
    }
    
    int rc = sqlite3_open(db_filename_.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error abriendo base de datos: " << sqlite3_errmsg(db_) << std::endl;
        return false;
    }
    
    connected_ = true;
    std::cout << "[DB] Conectado a base de datos: " << db_filename_ << std::endl;
    return true;
}

void DatabaseManager::disconnect() {
    if (connected_ && db_) {
        sqlite3_close(db_);
        db_ = nullptr;
        connected_ = false;
        std::cout << "[DB] Desconectado de base de datos" << std::endl;
    }
}

bool DatabaseManager::initializeTables() {
    if (!connected_) {
        return false;
    }
    
    std::cout << "[DB] Inicializando tablas..." << std::endl;
    
    return createUsersTable() && 
           createGCodeFilesTable() && 
           createLogsTable() &&
           createDefaultUsers();
}

bool DatabaseManager::createUsersTable() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS users (
            id TEXT PRIMARY KEY,
            username TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL,
            privileges INTEGER NOT NULL,
            active INTEGER NOT NULL DEFAULT 1,
            created_at TEXT NOT NULL,
            last_login TEXT,
            last_ip TEXT
        );
    )";
    
    return executeQuery(sql);
}

bool DatabaseManager::createGCodeFilesTable() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS gcode_files (
            filename TEXT NOT NULL,
            owner_id TEXT NOT NULL,
            content TEXT NOT NULL,
            created_at TEXT NOT NULL,
            modified_at TEXT NOT NULL,
            file_size INTEGER NOT NULL,
            PRIMARY KEY (filename, owner_id)
        );
    )";
    
    return executeQuery(sql);
}

bool DatabaseManager::createLogsTable() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp TEXT NOT NULL,
            level TEXT NOT NULL,
            module TEXT NOT NULL,
            message TEXT NOT NULL,
            user_id TEXT,
            client_ip TEXT
        );
    )";
    
    return executeQuery(sql);
}

bool DatabaseManager::createDefaultUsers() {
    // Verificar si ya existen usuarios
    const char* check_sql = "SELECT COUNT(*) FROM users;";
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db_, check_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    
    int user_count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user_count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    
    if (user_count > 0) {
        std::cout << "[DB] Usuarios ya existen en la base de datos" << std::endl;
        return true;
    }
    
    // Crear usuarios por defecto
    std::cout << "[DB] Creando usuarios por defecto..." << std::endl;
    
    // Hash simple para el prototipo
    std::hash<std::string> hasher;
    std::string admin_hash = std::to_string(hasher("admin" + std::string("salt_robot3df")));
    std::string user1_hash = std::to_string(hasher("user1" + std::string("salt_robot3df")));
    std::string operator_hash = std::to_string(hasher("operator" + std::string("salt_robot3df")));
    
    const char* insert_sql = R"(
        INSERT INTO users (id, username, password_hash, privileges, created_at) VALUES
        ('admin', 'admin', ?, 1, datetime('now')),
        ('user1', 'user1', ?, 0, datetime('now')),
        ('operator', 'operator', ?, 0, datetime('now'));
    )";
    
    if (sqlite3_prepare_v2(db_, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DB] Error preparando inserción de usuarios: " << sqlite3_errmsg(db_) << std::endl;
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, admin_hash.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, user1_hash.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, operator_hash.c_str(), -1, SQLITE_STATIC);
    
    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    
    if (success) {
        std::cout << "[DB] Usuarios por defecto creados exitosamente" << std::endl;
    } else {
        std::cerr << "[DB] Error creando usuarios por defecto: " << sqlite3_errmsg(db_) << std::endl;
    }
    
    return success;
}

bool DatabaseManager::createUser(const User& user) {
    const char* sql = R"(
        INSERT INTO users (id, username, password_hash, privileges, active, created_at) 
        VALUES (?, ?, ?, ?, ?, ?);
    )";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    
    std::string created_at = TimeUtils::timeToString(user.created_at);
    int privileges = (user.privileges == UserPrivileges::ADMIN) ? 1 : 0;
    
    sqlite3_bind_text(stmt, 1, user.id.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, user.username.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, user.password_hash.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 4, privileges);
    sqlite3_bind_int(stmt, 5, user.active ? 1 : 0);
    sqlite3_bind_text(stmt, 6, created_at.c_str(), -1, SQLITE_STATIC);
    
    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    
    return success;
}

bool DatabaseManager::getUserByUsername(const std::string& username, User& user) {
    const char* sql = "SELECT id, username, password_hash, privileges, active, created_at FROM users WHERE username = ?;";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user = rowToUser(stmt);
        found = true;
    }
    
    sqlite3_finalize(stmt);
    return found;
}

std::vector<User> DatabaseManager::getAllUsers() {
    std::vector<User> users;
    const char* sql = "SELECT id, username, password_hash, privileges, active, created_at FROM users;";
    
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return users;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        users.push_back(rowToUser(stmt));
    }
    
    sqlite3_finalize(stmt);
    return users;
}

bool DatabaseManager::userExists(const std::string& username) {
    User user;
    return getUserByUsername(username, user);
}

bool DatabaseManager::executeQuery(const std::string& query) {
    char* error_message = nullptr;
    int rc = sqlite3_exec(db_, query.c_str(), nullptr, nullptr, &error_message);
    
    if (rc != SQLITE_OK) {
        std::cerr << "[DB] Error ejecutando consulta: " << error_message << std::endl;
        sqlite3_free(error_message);
        return false;
    }
    
    return true;
}

std::string DatabaseManager::getLastError() const {
    return sqlite3_errmsg(db_);
}

User DatabaseManager::rowToUser(sqlite3_stmt* stmt) const {
    User user;
    
    user.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    user.username = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    user.password_hash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    
    int privileges = sqlite3_column_int(stmt, 3);
    user.privileges = (privileges == 1) ? UserPrivileges::ADMIN : UserPrivileges::USER;
    
    user.active = (sqlite3_column_int(stmt, 4) == 1);
    
    // Para simplicidad, usar tiempo actual para created_at
    user.created_at = std::chrono::system_clock::now();
    
    return user;
}

// Implementaciones stub para métodos no críticos
bool DatabaseManager::saveGCodeFile(const GCodeFile& file) {
    // TODO: Implementar
    return true;
}

bool DatabaseManager::getGCodeFile(const std::string& filename, const std::string& owner_id, GCodeFile& file) {
    // TODO: Implementar
    return false;
}

std::vector<GCodeFile> DatabaseManager::getGCodeFilesByOwner(const std::string& owner_id) {
    // TODO: Implementar
    return {};
}

std::vector<GCodeFile> DatabaseManager::getAllGCodeFiles() {
    // TODO: Implementar
    return {};
}

bool DatabaseManager::deleteGCodeFile(const std::string& filename, const std::string& owner_id) {
    // TODO: Implementar
    return true;
}

bool DatabaseManager::saveLogEntry(const LogEntry& entry) {
    // TODO: Implementar
    return true;
}

std::vector<LogEntry> DatabaseManager::getLogEntries(size_t limit) {
    // TODO: Implementar
    return {};
}

std::vector<LogEntry> DatabaseManager::getLogEntriesByUser(const std::string& user_id, size_t limit) {
    // TODO: Implementar
    return {};
}

bool DatabaseManager::updateUser(const User& user) {
    // TODO: Implementar
    return false;
}

bool DatabaseManager::deleteUser(const std::string& username) {
    // TODO: Implementar
    return false;
}

GCodeFile DatabaseManager::rowToGCodeFile(sqlite3_stmt* stmt) const {
    // TODO: Implementar
    return GCodeFile("", "", "");
}

LogEntry DatabaseManager::rowToLogEntry(sqlite3_stmt* stmt) const {
    // TODO: Implementar
    return LogEntry("INFO", "DB", "Stub log entry");
}

std::string DatabaseManager::escapeString(const std::string& str) const {
    // TODO: Implementar escape proper
    return str;
}

} // namespace Robot3DF