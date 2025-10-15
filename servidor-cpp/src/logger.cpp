#include "logger.h"
#include <iostream>
#include <filesystem>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace Robot3DF {

// Implementación de LogEntry::toCSV()
std::string LogEntry::toCSV() const {
    std::ostringstream oss;
    oss << TimeUtils::timeToCSVString(timestamp) << ","
        << level << ","
        << module << ","
        << "\"" << message << "\","
        << user_id << ","
        << client_ip;
    return oss.str();
}

Logger::Logger(const std::string& log_directory, bool console_output, bool file_output)
    : log_directory_(log_directory), 
      console_output_enabled_(console_output),
      file_output_enabled_(file_output),
      min_log_level_(LogLevel::INFO) {}

Logger::~Logger() {
    close();
}

bool Logger::initialize() {
    std::cout << "[LOGGER] Inicializando logger..." << std::endl;
    
    if (!createLogDirectory()) {
        std::cerr << "[LOGGER] Error creando directorio de logs" << std::endl;
        return false;
    }
    
    if (file_output_enabled_) {
        log_filename_ = generateLogFilename();
        log_file_.open(log_filename_, std::ios::app);
        
        if (!log_file_.is_open()) {
            std::cerr << "[LOGGER] Error abriendo archivo de log: " << log_filename_ << std::endl;
            return false;
        }
        
        // Escribir header CSV si el archivo está vacío
        log_file_.seekp(0, std::ios::end);
        if (log_file_.tellp() == 0) {
            log_file_ << "Date,Time,Level,Module,Message,UserID,ClientIP" << std::endl;
        }
    }
    
    std::cout << "[LOGGER] Logger inicializado exitosamente" << std::endl;
    if (file_output_enabled_) {
        std::cout << "[LOGGER] Archivo de log: " << log_filename_ << std::endl;
    }
    
    return true;
}

void Logger::close() {
    if (log_file_.is_open()) {
        log_file_.close();
    }
}

void Logger::logInfo(const std::string& module, const std::string& message, 
                    const std::string& user_id, const std::string& client_ip) {
    LogEntry entry("INFO", module, message, user_id, client_ip);
    writeLogEntry(entry);
}

void Logger::logWarning(const std::string& module, const std::string& message,
                       const std::string& user_id, const std::string& client_ip) {
    LogEntry entry("WARNING", module, message, user_id, client_ip);
    writeLogEntry(entry);
}

void Logger::logError(const std::string& module, const std::string& message,
                     const std::string& user_id, const std::string& client_ip) {
    LogEntry entry("ERROR", module, message, user_id, client_ip);
    writeLogEntry(entry);
}

void Logger::logDebug(const std::string& module, const std::string& message,
                     const std::string& user_id, const std::string& client_ip) {
    LogEntry entry("DEBUG", module, message, user_id, client_ip);
    writeLogEntry(entry);
}

void Logger::logCritical(const std::string& module, const std::string& message,
                        const std::string& user_id, const std::string& client_ip) {
    LogEntry entry("CRITICAL", module, message, user_id, client_ip);
    writeLogEntry(entry);
}

void Logger::logRequest(const std::string& method_name, const std::string& user_id,
                       const std::string& client_ip, const std::string& details) {
    std::string message = "XML-RPC Request: " + method_name;
    if (!details.empty()) {
        message += " - " + details;
    }
    
    LogEntry entry("REQUEST", "XMLRPC", message, user_id, client_ip);
    writeLogEntry(entry);
}

void Logger::logResponse(const std::string& method_name, const std::string& user_id,
                        bool success, const std::string& message) {
    std::string log_message = "XML-RPC Response: " + method_name + " - " + 
                             (success ? "SUCCESS" : "ERROR");
    if (!message.empty()) {
        log_message += " - " + message;
    }
    
    LogEntry entry(success ? "INFO" : "ERROR", "XMLRPC", log_message, user_id);
    writeLogEntry(entry);
}

void Logger::logRobotCommand(const RobotCommand& command, const CommandResult& result) {
    std::string message = "Robot Command: " + command.getTypeString() + " - " +
                         (result.success ? "SUCCESS" : "ERROR") + " - " + result.message;
    
    LogEntry entry(result.success ? "INFO" : "ERROR", "ROBOT", message, command.user_id);
    writeLogEntry(entry);
}

void Logger::writeLogEntry(const LogEntry& entry) {
    if (!shouldLog(stringToLogLevel(entry.level))) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(log_mutex_);
    
    if (console_output_enabled_) {
        writeToConsole(entry);
    }
    
    if (file_output_enabled_ && log_file_.is_open()) {
        writeToFile(entry);
    }
}

void Logger::writeToConsole(const LogEntry& entry) {
    std::cout << formatForConsole(entry) << std::endl;
}

void Logger::writeToFile(const LogEntry& entry) {
    log_file_ << formatForCSV(entry) << std::endl;
    log_file_.flush();
}

std::string Logger::formatForConsole(const LogEntry& entry) const {
    std::ostringstream oss;
    
    // Timestamp
    oss << "[" << TimeUtils::timeToString(entry.timestamp) << "] ";
    
    // Level con colores (si el terminal lo soporta)
    if (entry.level == "ERROR" || entry.level == "CRITICAL") {
        oss << "\033[31m"; // Rojo
    } else if (entry.level == "WARNING") {
        oss << "\033[33m"; // Amarillo
    } else if (entry.level == "INFO") {
        oss << "\033[32m"; // Verde
    }
    
    oss << "[" << std::left << std::setw(8) << entry.level << "]";
    
    if (entry.level == "ERROR" || entry.level == "CRITICAL" || 
        entry.level == "WARNING" || entry.level == "INFO") {
        oss << "\033[0m"; // Reset color
    }
    
    oss << " [" << std::left << std::setw(10) << entry.module << "] ";
    oss << entry.message;
    
    if (!entry.user_id.empty()) {
        oss << " (User: " << entry.user_id << ")";
    }
    
    if (!entry.client_ip.empty()) {
        oss << " (IP: " << entry.client_ip << ")";
    }
    
    return oss.str();
}

std::string Logger::formatForCSV(const LogEntry& entry) const {
    return entry.toCSV();
}

Logger::LogLevel Logger::stringToLogLevel(const std::string& level) const {
    if (level == "DEBUG") return LogLevel::DEBUG;
    if (level == "INFO" || level == "REQUEST") return LogLevel::INFO;
    if (level == "WARNING") return LogLevel::WARNING;
    if (level == "ERROR") return LogLevel::ERROR;
    if (level == "CRITICAL") return LogLevel::CRITICAL;
    return LogLevel::INFO;
}

std::string Logger::logLevelToString(LogLevel level) const {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        default: return "INFO";
    }
}

std::string Logger::generateLogFilename() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::ostringstream oss;
    oss << log_directory_ << "/robot3df_" 
        << std::put_time(&tm, "%Y%m%d") << ".csv";
    
    return oss.str();
}

bool Logger::createLogDirectory() {
    try {
        if (!std::filesystem::exists(log_directory_)) {
            return std::filesystem::create_directories(log_directory_);
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[LOGGER] Error creando directorio: " << e.what() << std::endl;
        return false;
    }
}

bool Logger::shouldLog(LogLevel level) const {
    return level >= min_log_level_;
}

void Logger::setMinLogLevel(const std::string& level) {
    min_log_level_ = stringToLogLevel(level);
}

size_t Logger::getLogFileSize() const {
    if (!log_file_.is_open()) {
        return 0;
    }
    
    try {
        return std::filesystem::file_size(log_filename_);
    } catch (const std::exception& e) {
        return 0;
    }
}

void Logger::rotateLogs() {
    // TODO: Implementar rotación de logs
    std::cout << "[LOGGER] Log rotation no implementado aún" << std::endl;
}

// Métodos stub para funcionalidades avanzadas
std::vector<LogEntry> Logger::getRecentLogs(size_t count) const {
    // TODO: Implementar lectura de logs desde archivo
    return {};
}

std::vector<LogEntry> Logger::getLogsByUser(const std::string& user_id, size_t count) const {
    // TODO: Implementar filtro por usuario
    return {};
}

std::vector<LogEntry> Logger::getLogsByTimeRange(const std::chrono::system_clock::time_point& start,
                                               const std::chrono::system_clock::time_point& end) const {
    // TODO: Implementar filtro por rango de tiempo
    return {};
}

std::vector<LogEntry> Logger::getLogsByLevel(const std::string& level, size_t count) const {
    // TODO: Implementar filtro por nivel
    return {};
}

std::vector<LogEntry> Logger::parseLogFile(const std::string& filename) const {
    // TODO: Implementar parser de archivos CSV
    return {};
}

LogEntry Logger::parseLogLine(const std::string& line) const {
    // TODO: Implementar parser de línea CSV
    return LogEntry("INFO", "LOGGER", "Parsed log entry");
}

} // namespace Robot3DF