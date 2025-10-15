#ifndef ROBOT_CONTROLLER_H
#define ROBOT_CONTROLLER_H

#include <memory>
#include <vector>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>

#include "domain_objects.h"

namespace Robot3DF {

// Simulador de comunicación serie con el robot
class SerialCommunication {
private:
    std::atomic<bool> connected_;
    std::string port_name_;
    int baud_rate_;
    
public:
    SerialCommunication(const std::string& port = "/dev/ttyUSB0", int baud = 9600)
        : connected_(false), port_name_(port), baud_rate_(baud) {}
    
    bool connect();
    bool disconnect();
    bool isConnected() const { return connected_; }
    
    // Simulación de comandos G-Code
    bool sendGCode(const std::string& gcode, std::string& response);
    std::string getLastResponse() const;
};

// Controlador principal del robot
class RobotController {
private:
    std::unique_ptr<SerialCommunication> serial_comm_;
    RobotStatus robot_status_;
    RobotLimits robot_limits_;
    
    mutable std::mutex status_mutex_;
    std::atomic<bool> emergency_stop_;
    
    // Historial de comandos
    std::vector<std::pair<RobotCommand, CommandResult>> command_history_;
    mutable std::mutex history_mutex_;
    size_t max_history_size_ = 1000;
    
    // Thread para actualización de estado
    std::thread status_thread_;
    std::atomic<bool> status_thread_running_;
    
public:
    RobotController();
    ~RobotController();
    
    // Inicialización
    bool initialize();
    void shutdown();
    
    // Control de conexión
    CommandResult connectRobot();
    CommandResult disconnectRobot();
    bool isConnected() const;
    
    // Control de motores
    CommandResult enableMotors();
    CommandResult disableMotors();
    bool areMotorsEnabled() const;
    
    // Movimiento
    CommandResult moveToPosition(const Position3D& position, double velocity = 0.0);
    CommandResult moveToHome();
    Position3D getCurrentPosition() const;
    bool isMoving() const;
    
    // Efector final
    CommandResult activateEffector();
    CommandResult deactivateEffector();
    bool isEffectorActive() const;
    
    // Modo de trabajo
    CommandResult setWorkMode(WorkMode mode, CoordinateSystem coord_system);
    WorkMode getWorkMode() const;
    CoordinateSystem getCoordinateSystem() const;
    
    // Estado general
    RobotStatus getStatus() const;
    RobotLimits getLimits() const;
    
    // Parada de emergencia
    CommandResult emergencyStop();
    bool isEmergencyStopActive() const;
    CommandResult resetEmergencyStop();
    
    // Historial de comandos
    std::vector<std::pair<RobotCommand, CommandResult>> getCommandHistory(size_t count = 10) const;
    void addCommandToHistory(const RobotCommand& command, const CommandResult& result);
    
    // Validaciones
    bool validatePosition(const Position3D& position, std::string& error_message) const;
    bool validateVelocity(double velocity, std::string& error_message) const;
    
    // Ejecución de archivos G-Code (simulado)
    CommandResult executeGCodeFile(const std::string& filename, const std::string& file_content);
    
private:
    void updateStatusLoop();
    void simulateMovement(const Position3D& target_position, double velocity);
    std::string generateGCodeCommand(const Position3D& position, double velocity = 0.0) const;
    CommandResult processGCodeResponse(const std::string& response) const;
    
    // Simulación de hardware
    void simulateHardwareDelay(int milliseconds = 100);
    bool simulateHardwareSuccess(double success_rate = 0.95);
};

} // namespace Robot3DF

#endif // ROBOT_CONTROLLER_H