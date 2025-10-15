#ifndef DOMAIN_OBJECTS_H
#define DOMAIN_OBJECTS_H

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <memory>

namespace Robot3DF {

// Estructura para coordenadas 3D
struct Position3D {
    double x = 0.0;
    double y = 0.0; 
    double z = 0.0;
    
    Position3D() = default;
    Position3D(double x, double y, double z) : x(x), y(y), z(z) {}
    
    std::string toString() const {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + ")";
    }
};

// Límites de movimiento del robot
struct RobotLimits {
    Position3D min_position{-500.0, -500.0, 0.0};
    Position3D max_position{500.0, 500.0, 400.0};
    double max_velocity_linear = 100.0;  // mm/s
    double max_velocity_xy = 80.0;       // mm/s
    double max_velocity_z = 50.0;        // mm/s
};

// Estados del robot
enum class RobotConnectionState {
    DISCONNECTED,
    CONNECTED,
    ERROR
};

enum class RobotMotorState {
    DISABLED,
    ENABLED,
    ERROR
};

enum class EffectorState {
    INACTIVE,
    ACTIVE,
    ERROR
};

enum class WorkMode {
    MANUAL,
    AUTOMATIC
};

enum class CoordinateSystem {
    ABSOLUTE,
    RELATIVE
};

// Estado completo del robot
struct RobotStatus {
    RobotConnectionState connection = RobotConnectionState::DISCONNECTED;
    RobotMotorState motors = RobotMotorState::DISABLED;
    EffectorState effector = EffectorState::INACTIVE;
    Position3D current_position;
    WorkMode work_mode = WorkMode::MANUAL;
    CoordinateSystem coordinate_system = CoordinateSystem::ABSOLUTE;
    bool is_moving = false;
    std::string last_error;
    std::chrono::system_clock::time_point last_update;
    
    RobotStatus() {
        last_update = std::chrono::system_clock::now();
    }
};

// Tipos de comando
enum class CommandType {
    CONNECT,
    DISCONNECT,
    ENABLE_MOTORS,
    DISABLE_MOTORS,
    MOVE_TO,
    MOVE_HOME,
    ACTIVATE_EFFECTOR,
    DEACTIVATE_EFFECTOR,
    SET_WORK_MODE,
    EXECUTE_GCODE_FILE,
    EMERGENCY_STOP
};

// Comando del robot
struct RobotCommand {
    CommandType type;
    std::string user_id;
    std::map<std::string, std::string> parameters;
    std::chrono::system_clock::time_point timestamp;
    std::string session_token;
    
    RobotCommand(CommandType t, const std::string& user) 
        : type(t), user_id(user) {
        timestamp = std::chrono::system_clock::now();
    }
    
    std::string getTypeString() const {
        switch(type) {
            case CommandType::CONNECT: return "CONNECT";
            case CommandType::DISCONNECT: return "DISCONNECT";
            case CommandType::ENABLE_MOTORS: return "ENABLE_MOTORS";
            case CommandType::DISABLE_MOTORS: return "DISABLE_MOTORS";
            case CommandType::MOVE_TO: return "MOVE_TO";
            case CommandType::MOVE_HOME: return "MOVE_HOME";
            case CommandType::ACTIVATE_EFFECTOR: return "ACTIVATE_EFFECTOR";
            case CommandType::DEACTIVATE_EFFECTOR: return "DEACTIVATE_EFFECTOR";
            case CommandType::SET_WORK_MODE: return "SET_WORK_MODE";
            case CommandType::EXECUTE_GCODE_FILE: return "EXECUTE_GCODE_FILE";
            case CommandType::EMERGENCY_STOP: return "EMERGENCY_STOP";
            default: return "UNKNOWN";
        }
    }
};

// Resultado de ejecución de comando
struct CommandResult {
    bool success = false;
    std::string message;
    std::map<std::string, std::string> data;
    std::chrono::system_clock::time_point timestamp;
    
    CommandResult() {
        timestamp = std::chrono::system_clock::now();
    }
    
    CommandResult(bool success, const std::string& message) 
        : success(success), message(message) {
        timestamp = std::chrono::system_clock::now();
    }
};

// Privilegios de usuario
enum class UserPrivileges {
    USER,
    ADMIN
};

// Usuario del sistema
struct User {
    std::string id;
    std::string username;
    std::string password_hash;
    UserPrivileges privileges = UserPrivileges::USER;
    bool active = true;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_login;
    std::string last_ip;
    
    User() {
        created_at = std::chrono::system_clock::now();
    }
    
    User(const std::string& username, const std::string& password_hash, UserPrivileges priv = UserPrivileges::USER)
        : username(username), password_hash(password_hash), privileges(priv) {
        id = username; // Simplificado para el prototipo
        created_at = std::chrono::system_clock::now();
    }
    
    bool isAdmin() const {
        return privileges == UserPrivileges::ADMIN;
    }
    
    std::string getPrivilegeString() const {
        return (privileges == UserPrivileges::ADMIN) ? "admin" : "user";
    }
};

// Sesión de usuario
struct UserSession {
    std::string user_id;
    std::string session_id;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point last_accessed;
    bool is_active;
    std::string client_ip;
    
    // Constructor por defecto
    UserSession() : is_active(false), 
                   created_at(std::chrono::system_clock::now()),
                   last_accessed(std::chrono::system_clock::now()) {}
    
    UserSession(const std::string& user_id, const std::string& client_ip) 
        : user_id(user_id), client_ip(client_ip), is_active(true) {
        created_at = std::chrono::system_clock::now();
        last_accessed = created_at;
        
        // Generar session_id simple (en producción usar algo más seguro)
        session_id = "session_" + user_id + "_" + std::to_string(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                created_at.time_since_epoch()).count());
    }
    
    bool isValid() const {
        return is_active;
    }
};

// Entrada de log
struct LogEntry {
    std::chrono::system_clock::time_point timestamp;
    std::string level;
    std::string module;
    std::string message;
    std::string user_id;
    std::string client_ip;
    
    LogEntry(const std::string& level, const std::string& module, 
             const std::string& message, const std::string& user_id = "",
             const std::string& client_ip = "") 
        : level(level), module(module), message(message), 
          user_id(user_id), client_ip(client_ip) {
        timestamp = std::chrono::system_clock::now();
    }
    
    std::string toCSV() const;
};

// Archivo G-Code
struct GCodeFile {
    std::string filename;
    std::string owner_id;
    std::string content;
    std::chrono::system_clock::time_point created_at;
    std::chrono::system_clock::time_point modified_at;
    size_t file_size;
    
    GCodeFile(const std::string& filename, const std::string& owner_id, const std::string& content)
        : filename(filename), owner_id(owner_id), content(content) {
        created_at = std::chrono::system_clock::now();
        modified_at = created_at;
        file_size = content.size();
    }
};

// Respuesta XML-RPC estándar
struct XMLRPCResponse {
    bool success = false;
    std::string message;
    std::map<std::string, std::string> data;
    
    XMLRPCResponse() = default;
    XMLRPCResponse(bool success, const std::string& message) 
        : success(success), message(message) {}
    
    XMLRPCResponse(bool success, const std::string& message, 
                   const std::map<std::string, std::string>& data)
        : success(success), message(message), data(data) {}
};

// Utilidades para conversión de tiempo
class TimeUtils {
public:
    static std::string timeToString(const std::chrono::system_clock::time_point& timepoint) {
        auto time_t = std::chrono::system_clock::to_time_t(timepoint);
        auto tm = *std::localtime(&time_t);
        char buffer[100];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);
        return std::string(buffer);
    }
    
    static std::string timeToCSVString(const std::chrono::system_clock::time_point& timepoint) {
        auto time_t = std::chrono::system_clock::to_time_t(timepoint);
        auto tm = *std::localtime(&time_t);
        char buffer[100];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d,%H:%M:%S", &tm);
        return std::string(buffer);
    }
};

} // namespace Robot3DF

#endif // DOMAIN_OBJECTS_H