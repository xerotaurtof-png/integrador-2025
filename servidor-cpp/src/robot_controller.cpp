#include "robot_controller.h"
#include <thread>
#include <chrono>
#include <iostream>
#include <random>

namespace Robot3DF {

// Implementación de SerialCommunication (simulada)
bool SerialCommunication::connect() {
    std::cout << "[SERIAL] Simulando conexión al puerto " << port_name_ << "..." << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    connected_ = true;
    std::cout << "[SERIAL] Conexión establecida" << std::endl;
    return true;
}

bool SerialCommunication::disconnect() {
    std::cout << "[SERIAL] Desconectando..." << std::endl;
    connected_ = false;
    return true;
}

bool SerialCommunication::sendGCode(const std::string& gcode, std::string& response) {
    if (!connected_) {
        response = "ERROR: No conectado";
        return false;
    }
    
    std::cout << "[SERIAL] Enviando G-Code: " << gcode << std::endl;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Simular respuesta exitosa
    response = "OK";
    return true;
}

std::string SerialCommunication::getLastResponse() const {
    return "OK";
}

// Implementación de RobotController
RobotController::RobotController() 
    : emergency_stop_(false), status_thread_running_(false), max_history_size_(1000) {
    
    serial_comm_ = std::make_unique<SerialCommunication>();
    
    // Configurar límites por defecto
    robot_limits_.min_position = Position3D(-500.0, -500.0, 0.0);
    robot_limits_.max_position = Position3D(500.0, 500.0, 400.0);
    robot_limits_.max_velocity_linear = 100.0;
    robot_limits_.max_velocity_xy = 80.0;
    robot_limits_.max_velocity_z = 50.0;
}

RobotController::~RobotController() {
    shutdown();
}

bool RobotController::initialize() {
    std::cout << "[ROBOT] Inicializando controlador del robot..." << std::endl;
    
    // Inicializar estado
    robot_status_.connection = RobotConnectionState::DISCONNECTED;
    robot_status_.motors = RobotMotorState::DISABLED;
    robot_status_.effector = EffectorState::INACTIVE;
    robot_status_.current_position = Position3D(0.0, 0.0, 0.0);
    robot_status_.work_mode = WorkMode::MANUAL;
    robot_status_.coordinate_system = CoordinateSystem::ABSOLUTE;
    robot_status_.is_moving = false;
    
    // Iniciar thread de actualización de estado
    status_thread_running_ = true;
    status_thread_ = std::thread(&RobotController::updateStatusLoop, this);
    
    std::cout << "[ROBOT] Controlador inicializado correctamente" << std::endl;
    return true;
}

void RobotController::shutdown() {
    std::cout << "[ROBOT] Cerrando controlador del robot..." << std::endl;
    
    // Detener thread de estado
    status_thread_running_ = false;
    if (status_thread_.joinable()) {
        status_thread_.join();
    }
    
    // Desconectar robot si está conectado
    if (isConnected()) {
        serial_comm_->disconnect();
    }
    
    std::cout << "[ROBOT] Controlador cerrado" << std::endl;
}

CommandResult RobotController::connectRobot() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    if (robot_status_.connection == RobotConnectionState::CONNECTED) {
        return CommandResult(false, "Robot ya está conectado");
    }
    
    if (serial_comm_->connect()) {
        robot_status_.connection = RobotConnectionState::CONNECTED;
        std::cout << "[ROBOT] Robot conectado exitosamente" << std::endl;
        return CommandResult(true, "Robot conectado exitosamente");
    } else {
        robot_status_.connection = RobotConnectionState::ERROR;
        return CommandResult(false, "Error al conectar con el robot");
    }
}

CommandResult RobotController::disconnectRobot() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    if (robot_status_.connection == RobotConnectionState::DISCONNECTED) {
        return CommandResult(false, "Robot ya está desconectado");
    }
    
    serial_comm_->disconnect();
    robot_status_.connection = RobotConnectionState::DISCONNECTED;
    robot_status_.motors = RobotMotorState::DISABLED;
    
    std::cout << "[ROBOT] Robot desconectado" << std::endl;
    return CommandResult(true, "Robot desconectado exitosamente");
}

bool RobotController::isConnected() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.connection == RobotConnectionState::CONNECTED;
}

CommandResult RobotController::enableMotors() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    if (robot_status_.connection != RobotConnectionState::CONNECTED) {
        return CommandResult(false, "Robot no está conectado");
    }
    
    if (robot_status_.motors == RobotMotorState::ENABLED) {
        return CommandResult(false, "Motores ya están habilitados");
    }
    
    // Simular habilitación de motores
    simulateHardwareDelay(200);
    
    if (simulateHardwareSuccess()) {
        robot_status_.motors = RobotMotorState::ENABLED;
        std::cout << "[ROBOT] Motores habilitados" << std::endl;
        return CommandResult(true, "Motores habilitados exitosamente");
    } else {
        robot_status_.motors = RobotMotorState::ERROR;
        return CommandResult(false, "Error al habilitar motores");
    }
}

CommandResult RobotController::disableMotors() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    robot_status_.motors = RobotMotorState::DISABLED;
    robot_status_.is_moving = false;
    
    std::cout << "[ROBOT] Motores deshabilitados" << std::endl;
    return CommandResult(true, "Motores deshabilitados");
}

bool RobotController::areMotorsEnabled() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.motors == RobotMotorState::ENABLED;
}

CommandResult RobotController::moveToPosition(const Position3D& position, double velocity) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    // Validaciones
    if (robot_status_.connection != RobotConnectionState::CONNECTED) {
        return CommandResult(false, "Robot no está conectado");
    }
    
    if (robot_status_.motors != RobotMotorState::ENABLED) {
        return CommandResult(false, "Motores no están habilitados");
    }
    
    if (robot_status_.is_moving) {
        return CommandResult(false, "Robot ya está en movimiento");
    }
    
    std::string error_message;
    if (!validatePosition(position, error_message)) {
        return CommandResult(false, error_message);
    }
    
    if (velocity > 0.0 && !validateVelocity(velocity, error_message)) {
        return CommandResult(false, error_message);
    }
    
    // Simular movimiento
    robot_status_.is_moving = true;
    
    // En un thread separado simular el movimiento
    std::thread([this, position, velocity]() {
        simulateMovement(position, velocity);
    }).detach();
    
    std::cout << "[ROBOT] Iniciando movimiento a " << position.toString() << std::endl;
    return CommandResult(true, "Movimiento iniciado a " + position.toString());
}

CommandResult RobotController::moveToHome() {
    Position3D home(0.0, 0.0, 0.0);
    return moveToPosition(home, 20.0); // Velocidad moderada para ir a home
}

Position3D RobotController::getCurrentPosition() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.current_position;
}

bool RobotController::isMoving() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.is_moving;
}

CommandResult RobotController::activateEffector() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    if (robot_status_.connection != RobotConnectionState::CONNECTED) {
        return CommandResult(false, "Robot no está conectado");
    }
    
    robot_status_.effector = EffectorState::ACTIVE;
    std::cout << "[ROBOT] Efector final activado" << std::endl;
    return CommandResult(true, "Efector final activado");
}

CommandResult RobotController::deactivateEffector() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    robot_status_.effector = EffectorState::INACTIVE;
    std::cout << "[ROBOT] Efector final desactivado" << std::endl;
    return CommandResult(true, "Efector final desactivado");
}

bool RobotController::isEffectorActive() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.effector == EffectorState::ACTIVE;
}

CommandResult RobotController::setWorkMode(WorkMode mode, CoordinateSystem coord_system) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    robot_status_.work_mode = mode;
    robot_status_.coordinate_system = coord_system;
    
    std::string mode_str = (mode == WorkMode::MANUAL) ? "manual" : "automático";
    std::string coord_str = (coord_system == CoordinateSystem::ABSOLUTE) ? "absoluto" : "relativo";
    
    std::cout << "[ROBOT] Modo cambiado a: " << mode_str << " (" << coord_str << ")" << std::endl;
    return CommandResult(true, "Modo establecido: " + mode_str + " (" + coord_str + ")");
}

WorkMode RobotController::getWorkMode() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.work_mode;
}

CoordinateSystem RobotController::getCoordinateSystem() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_.coordinate_system;
}

RobotStatus RobotController::getStatus() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return robot_status_;
}

RobotLimits RobotController::getLimits() const {
    return robot_limits_;
}

CommandResult RobotController::emergencyStop() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    emergency_stop_ = true;
    robot_status_.is_moving = false;
    robot_status_.motors = RobotMotorState::DISABLED;
    
    std::cout << "[ROBOT] ¡PARADA DE EMERGENCIA ACTIVADA!" << std::endl;
    return CommandResult(true, "Parada de emergencia activada");
}

bool RobotController::isEmergencyStopActive() const {
    return emergency_stop_;
}

CommandResult RobotController::resetEmergencyStop() {
    std::lock_guard<std::mutex> lock(status_mutex_);
    
    emergency_stop_ = false;
    std::cout << "[ROBOT] Parada de emergencia restablecida" << std::endl;
    return CommandResult(true, "Parada de emergencia restablecida");
}

std::vector<std::pair<RobotCommand, CommandResult>> RobotController::getCommandHistory(size_t count) const {
    std::lock_guard<std::mutex> lock(history_mutex_);
    
    size_t start = (command_history_.size() > count) ? command_history_.size() - count : 0;
    return std::vector<std::pair<RobotCommand, CommandResult>>(
        command_history_.begin() + start, command_history_.end());
}

void RobotController::addCommandToHistory(const RobotCommand& command, const CommandResult& result) {
    std::lock_guard<std::mutex> lock(history_mutex_);
    
    command_history_.push_back({command, result});
    
    // Mantener tamaño máximo del historial
    if (command_history_.size() > max_history_size_) {
        command_history_.erase(command_history_.begin(), 
            command_history_.begin() + (command_history_.size() - max_history_size_));
    }
}

bool RobotController::validatePosition(const Position3D& position, std::string& error_message) const {
    if (position.x < robot_limits_.min_position.x || position.x > robot_limits_.max_position.x) {
        error_message = "Coordenada X fuera de límites (" + 
                       std::to_string(robot_limits_.min_position.x) + " a " + 
                       std::to_string(robot_limits_.max_position.x) + ")";
        return false;
    }
    
    if (position.y < robot_limits_.min_position.y || position.y > robot_limits_.max_position.y) {
        error_message = "Coordenada Y fuera de límites (" + 
                       std::to_string(robot_limits_.min_position.y) + " a " + 
                       std::to_string(robot_limits_.max_position.y) + ")";
        return false;
    }
    
    if (position.z < robot_limits_.min_position.z || position.z > robot_limits_.max_position.z) {
        error_message = "Coordenada Z fuera de límites (" + 
                       std::to_string(robot_limits_.min_position.z) + " a " + 
                       std::to_string(robot_limits_.max_position.z) + ")";
        return false;
    }
    
    return true;
}

bool RobotController::validateVelocity(double velocity, std::string& error_message) const {
    if (velocity <= 0.0) {
        error_message = "Velocidad debe ser mayor que 0";
        return false;
    }
    
    if (velocity > robot_limits_.max_velocity_linear) {
        error_message = "Velocidad excede el máximo permitido (" + 
                       std::to_string(robot_limits_.max_velocity_linear) + " mm/s)";
        return false;
    }
    
    return true;
}

CommandResult RobotController::executeGCodeFile(const std::string& filename, const std::string& file_content) {
    // TODO: Implementar ejecución de archivos G-Code
    std::cout << "[ROBOT] Simulando ejecución de archivo G-Code: " << filename << std::endl;
    return CommandResult(true, "Archivo G-Code ejecutado: " + filename);
}

// Métodos privados
void RobotController::updateStatusLoop() {
    while (status_thread_running_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        std::lock_guard<std::mutex> lock(status_mutex_);
        robot_status_.last_update = std::chrono::system_clock::now();
        
        // Verificar parada de emergencia
        if (emergency_stop_) {
            robot_status_.is_moving = false;
            robot_status_.motors = RobotMotorState::DISABLED;
        }
    }
}

void RobotController::simulateMovement(const Position3D& target_position, double velocity) {
    double actual_velocity = (velocity > 0.0) ? velocity : 10.0; // velocidad por defecto
    
    Position3D current_pos;
    {
        std::lock_guard<std::mutex> lock(status_mutex_);
        current_pos = robot_status_.current_position;
    }
    
    // Calcular distancia total
    double dx = target_position.x - current_pos.x;
    double dy = target_position.y - current_pos.y;
    double dz = target_position.z - current_pos.z;
    double distance = std::sqrt(dx*dx + dy*dy + dz*dz);
    
    if (distance < 0.1) {
        // Ya estamos en la posición objetivo
        std::lock_guard<std::mutex> lock(status_mutex_);
        robot_status_.is_moving = false;
        return;
    }
    
    // Calcular tiempo de movimiento
    double move_time = distance / actual_velocity; // segundos
    int steps = std::max(10, static_cast<int>(move_time * 10)); // 10 pasos por segundo
    double step_time = move_time / steps;
    
    std::cout << "[ROBOT] Movimiento simulado: " << distance << "mm en " << move_time << "s" << std::endl;
    
    for (int i = 1; i <= steps; ++i) {
        if (emergency_stop_ || !status_thread_running_) {
            break;
        }
        
        double progress = static_cast<double>(i) / steps;
        
        Position3D new_pos;
        new_pos.x = current_pos.x + dx * progress;
        new_pos.y = current_pos.y + dy * progress;
        new_pos.z = current_pos.z + dz * progress;
        
        {
            std::lock_guard<std::mutex> lock(status_mutex_);
            robot_status_.current_position = new_pos;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(step_time * 1000)));
    }
    
    // Movimiento completado
    {
        std::lock_guard<std::mutex> lock(status_mutex_);
        robot_status_.current_position = target_position;
        robot_status_.is_moving = false;
    }
    
    std::cout << "[ROBOT] Movimiento completado a " << target_position.toString() << std::endl;
}

std::string RobotController::generateGCodeCommand(const Position3D& position, double velocity) const {
    std::string gcode = "G01 X" + std::to_string(position.x) + 
                       " Y" + std::to_string(position.y) + 
                       " Z" + std::to_string(position.z);
    
    if (velocity > 0.0) {
        gcode += " F" + std::to_string(velocity * 60); // G-Code usa mm/min
    }
    
    return gcode;
}

CommandResult RobotController::processGCodeResponse(const std::string& response) const {
    if (response == "OK" || response.find("OK") != std::string::npos) {
        return CommandResult(true, "Comando ejecutado correctamente");
    } else {
        return CommandResult(false, "Error en comando G-Code: " + response);
    }
}

void RobotController::simulateHardwareDelay(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

bool RobotController::simulateHardwareSuccess(double success_rate) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<> dis(0.0, 1.0);
    
    return dis(gen) < success_rate;
}

} // namespace Robot3DF