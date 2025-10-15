#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <memory>
#include <vector>

#include "domain_objects.h"

namespace Robot3DF {

class Logger {
private:
    std::string log_directory_;
    std::string log_filename_;
    std::ofstream log_file_;
    mutable std::mutex log_mutex_;
    
    bool console_output_enabled_;
    bool file_output_enabled_;
    
    // Configuración de logging
    enum class LogLevel {
        DEBUG = 0,
        INFO = 1,
        WARNING = 2,
        ERROR = 3,
        CRITICAL = 4
    };
    
    LogLevel min_log_level_;
    
public:
    explicit Logger(const std::string& log_directory = "logs", 
                   bool console_output = true, bool file_output = true);
    ~Logger();
    
    // Inicialización
    bool initialize();
    void close();
    
    // Logging de eventos del servidor
    void logInfo(const std::string& module, const std::string& message, 
                const std::string& user_id = "", const std::string& client_ip = "");
    void logWarning(const std::string& module, const std::string& message,
                   const std::string& user_id = "", const std::string& client_ip = "");
    void logError(const std::string& module, const std::string& message,
                 const std::string& user_id = "", const std::string& client_ip = "");
    void logDebug(const std::string& module, const std::string& message,
                 const std::string& user_id = "", const std::string& client_ip = "");
    void logCritical(const std::string& module, const std::string& message,
                    const std::string& user_id = "", const std::string& client_ip = "");
    
    // Logging de peticiones XML-RPC
    void logRequest(const std::string& method_name, const std::string& user_id,
                   const std::string& client_ip, const std::string& details = "");
    void logResponse(const std::string& method_name, const std::string& user_id,
                    bool success, const std::string& message = "");
    
    // Logging de comandos del robot
    void logRobotCommand(const RobotCommand& command, const CommandResult& result);
    
    // Consulta de logs
    std::vector<LogEntry> getRecentLogs(size_t count = 100) const;
    std::vector<LogEntry> getLogsByUser(const std::string& user_id, size_t count = 100) const;
    std::vector<LogEntry> getLogsByTimeRange(const std::chrono::system_clock::time_point& start,
                                           const std::chrono::system_clock::time_point& end) const;
    std::vector<LogEntry> getLogsByLevel(const std::string& level, size_t count = 100) const;
    
    // Configuración
    void setMinLogLevel(const std::string& level);
    void setConsoleOutput(bool enabled) { console_output_enabled_ = enabled; }
    void setFileOutput(bool enabled) { file_output_enabled_ = enabled; }
    
    // Utilidades
    std::string getCurrentLogFilename() const { return log_filename_; }
    size_t getLogFileSize() const;
    void rotateLogs(); // Rotar archivos de log si son muy grandes
    
private:
    void writeLogEntry(const LogEntry& entry);
    void writeToConsole(const LogEntry& entry);
    void writeToFile(const LogEntry& entry);
    
    LogLevel stringToLogLevel(const std::string& level) const;
    std::string logLevelToString(LogLevel level) const;
    
    std::string generateLogFilename() const;
    bool createLogDirectory();
    
    // Formatters
    std::string formatForConsole(const LogEntry& entry) const;
    std::string formatForCSV(const LogEntry& entry) const;
    
    // Parsing de logs existentes (para consultas)
    std::vector<LogEntry> parseLogFile(const std::string& filename) const;
    LogEntry parseLogLine(const std::string& line) const;
    
    // Validaciones
    bool shouldLog(LogLevel level) const;
};

} // namespace Robot3DF

#endif // LOGGER_H