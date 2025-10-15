#include "xml_rpc_server.h"
#include "database_manager.h"
#include <iostream>
#include <thread>
#include <chrono>

namespace Robot3DF {

// Implementación de XMLRPCMethod base
bool XMLRPCMethod::validateSession(const std::string& token, std::string& user_id) {
    return user_manager_->validateSession(token, user_id);
}

bool XMLRPCMethod::requireAdmin(const std::string& token) {
    std::string user_id;
    if (!validateSession(token, user_id)) {
        return false;
    }
    return user_manager_->isUserAdmin(user_id);
}

std::string XMLRPCMethod::getClientIP() {
    // TODO: Implementar extracción de IP del cliente
    return "127.0.0.1";
}

void XMLRPCMethod::logRequest(const std::string& method, const std::string& user_id, 
                             const std::string& details) {
    logger_->logRequest(method, user_id, getClientIP(), details);
}

// Implementación de AuthenticateMethod
void AuthenticateMethod::execute(xmlrpc_c::paramList const& paramList,
                                xmlrpc_c::value* const retvalP) {
    try {
        std::string username = paramList.getString(0);
        std::string password = paramList.getString(1);
        std::string client_ip = getClientIP();
        
        logRequest("authenticate", username, "Login attempt");
        
        std::string token = user_manager_->authenticate(username, password, client_ip);
        
        std::map<std::string, xmlrpc_c::value> response;
        
        if (!token.empty()) {
            // Autenticación exitosa
            bool is_admin = user_manager_->isUserAdmin(username);
            
            response["success"] = xmlrpc_c::value_boolean(true);
            response["sessionToken"] = xmlrpc_c::value_string(token);
            response["privileges"] = xmlrpc_c::value_string(is_admin ? "admin" : "user");
            response["message"] = xmlrpc_c::value_string("Login exitoso");
            
            logger_->logInfo("AUTH", "Login exitoso para usuario " + username, username, client_ip);
        } else {
            // Autenticación fallida
            response["success"] = xmlrpc_c::value_boolean(false);
            response["message"] = xmlrpc_c::value_string("Credenciales inválidas");
            
            logger_->logWarning("AUTH", "Login fallido para usuario " + username, username, client_ip);
        }
        
        *retvalP = xmlrpc_c::value_struct(response);
        
    } catch (const std::exception& e) {
        logger_->logError("AUTH", "Error en autenticación: " + std::string(e.what()));
        
        std::map<std::string, xmlrpc_c::value> error_response;
        error_response["success"] = xmlrpc_c::value_boolean(false);
        error_response["message"] = xmlrpc_c::value_string("Error del servidor");
        *retvalP = xmlrpc_c::value_struct(error_response);
    }
}

// Implementación de GetStatusMethod
void GetStatusMethod::execute(xmlrpc_c::paramList const& paramList,
                             xmlrpc_c::value* const retvalP) {
    try {
        std::string token = paramList.getString(0);
        std::string user_id;
        
        if (!validateSession(token, user_id)) {
            std::map<std::string, xmlrpc_c::value> error_response;
            error_response["success"] = xmlrpc_c::value_boolean(false);
            error_response["message"] = xmlrpc_c::value_string("Sesión inválida");
            *retvalP = xmlrpc_c::value_struct(error_response);
            return;
        }
        
        logRequest("robot.getStatus", user_id);
        
        RobotStatus status = robot_controller_->getStatus();
        
        std::map<std::string, xmlrpc_c::value> data;
        data["connected"] = xmlrpc_c::value_boolean(status.connection == RobotConnectionState::CONNECTED);
        data["motorsEnabled"] = xmlrpc_c::value_boolean(status.motors == RobotMotorState::ENABLED);
        data["effectorActive"] = xmlrpc_c::value_boolean(status.effector == EffectorState::ACTIVE);
        data["isMoving"] = xmlrpc_c::value_boolean(status.is_moving);
        data["workMode"] = xmlrpc_c::value_string(status.work_mode == WorkMode::MANUAL ? "manual" : "automatic");
        data["coordinateSystem"] = xmlrpc_c::value_string(status.coordinate_system == CoordinateSystem::ABSOLUTE ? "absolute" : "relative");
        
        // Posición
        std::map<std::string, xmlrpc_c::value> position;
        position["x"] = xmlrpc_c::value_double(status.current_position.x);
        position["y"] = xmlrpc_c::value_double(status.current_position.y);
        position["z"] = xmlrpc_c::value_double(status.current_position.z);
        data["position"] = xmlrpc_c::value_struct(position);
        
        std::map<std::string, xmlrpc_c::value> response;
        response["success"] = xmlrpc_c::value_boolean(true);
        response["data"] = xmlrpc_c::value_struct(data);
        response["message"] = xmlrpc_c::value_string("Estado obtenido correctamente");
        
        *retvalP = xmlrpc_c::value_struct(response);
        
    } catch (const std::exception& e) {
        logger_->logError("ROBOT", "Error obteniendo estado: " + std::string(e.what()));
        
        std::map<std::string, xmlrpc_c::value> error_response;
        error_response["success"] = xmlrpc_c::value_boolean(false);
        error_response["message"] = xmlrpc_c::value_string("Error obteniendo estado del robot");
        *retvalP = xmlrpc_c::value_struct(error_response);
    }
}

// Implementación de RobotConnectMethod
void RobotConnectMethod::execute(xmlrpc_c::paramList const& paramList,
                                xmlrpc_c::value* const retvalP) {
    try {
        std::string token = paramList.getString(0);
        
        if (!requireAdmin(token)) {
            std::map<std::string, xmlrpc_c::value> error_response;
            error_response["success"] = xmlrpc_c::value_boolean(false);
            error_response["message"] = xmlrpc_c::value_string("Requiere privilegios de administrador");
            *retvalP = xmlrpc_c::value_struct(error_response);
            return;
        }
        
        std::string user_id;
        validateSession(token, user_id);
        logRequest("robot.connect", user_id);
        
        CommandResult result = robot_controller_->connectRobot();
        
        std::map<std::string, xmlrpc_c::value> response;
        response["success"] = xmlrpc_c::value_boolean(result.success);
        response["message"] = xmlrpc_c::value_string(result.message);
        
        *retvalP = xmlrpc_c::value_struct(response);
        
    } catch (const std::exception& e) {
        logger_->logError("ROBOT", "Error conectando robot: " + std::string(e.what()));
        
        std::map<std::string, xmlrpc_c::value> error_response;
        error_response["success"] = xmlrpc_c::value_boolean(false);
        error_response["message"] = xmlrpc_c::value_string("Error conectando robot");
        *retvalP = xmlrpc_c::value_struct(error_response);
    }
}

// Implementación de EnableMotorsMethod  
void EnableMotorsMethod::execute(xmlrpc_c::paramList const& paramList,
                                xmlrpc_c::value* const retvalP) {
    try {
        std::string token = paramList.getString(0);
        std::string user_id;
        
        if (!validateSession(token, user_id)) {
            std::map<std::string, xmlrpc_c::value> error_response;
            error_response["success"] = xmlrpc_c::value_boolean(false);
            error_response["message"] = xmlrpc_c::value_string("Sesión inválida");
            *retvalP = xmlrpc_c::value_struct(error_response);
            return;
        }
        
        logRequest("robot.enableMotors", user_id);
        
        CommandResult result = robot_controller_->enableMotors();
        
        std::map<std::string, xmlrpc_c::value> response;
        response["success"] = xmlrpc_c::value_boolean(result.success);
        response["message"] = xmlrpc_c::value_string(result.message);
        
        *retvalP = xmlrpc_c::value_struct(response);
        
    } catch (const std::exception& e) {
        logger_->logError("ROBOT", "Error habilitando motores: " + std::string(e.what()));
        
        std::map<std::string, xmlrpc_c::value> error_response;
        error_response["success"] = xmlrpc_c::value_boolean(false);
        error_response["message"] = xmlrpc_c::value_string("Error habilitando motores");
        *retvalP = xmlrpc_c::value_struct(error_response);
    }
}

// Implementación básica de MoveToMethod
void MoveToMethod::execute(xmlrpc_c::paramList const& paramList,
                          xmlrpc_c::value* const retvalP) {
    try {
        std::string token = paramList.getString(0);
        double x = paramList.getDouble(1);
        double y = paramList.getDouble(2); 
        double z = paramList.getDouble(3);
        double velocity = (paramList.size() > 4) ? paramList.getDouble(4) : 10.0;
        
        std::string user_id;
        if (!validateSession(token, user_id)) {
            std::map<std::string, xmlrpc_c::value> error_response;
            error_response["success"] = xmlrpc_c::value_boolean(false);
            error_response["message"] = xmlrpc_c::value_string("Sesión inválida");
            *retvalP = xmlrpc_c::value_struct(error_response);
            return;
        }
        
        logRequest("robot.moveTo", user_id, "X:" + std::to_string(x) + " Y:" + std::to_string(y) + " Z:" + std::to_string(z));
        
        Position3D target(x, y, z);
        CommandResult result = robot_controller_->moveToPosition(target, velocity);
        
        std::map<std::string, xmlrpc_c::value> response;
        response["success"] = xmlrpc_c::value_boolean(result.success);
        response["message"] = xmlrpc_c::value_string(result.message);
        
        *retvalP = xmlrpc_c::value_struct(response);
        
    } catch (const std::exception& e) {
        logger_->logError("ROBOT", "Error en movimiento: " + std::string(e.what()));
        
        std::map<std::string, xmlrpc_c::value> error_response;
        error_response["success"] = xmlrpc_c::value_boolean(false);
        error_response["message"] = xmlrpc_c::value_string("Error en movimiento del robot");
        *retvalP = xmlrpc_c::value_struct(error_response);
    }
}

// Constructor de XMLRPCServer
XMLRPCServer::XMLRPCServer(int port, const std::string& log_dir) 
    : port_(port), log_directory_(log_dir), running_(false) {
    
    registry_ = std::make_unique<xmlrpc_c::registry>();
}

XMLRPCServer::~XMLRPCServer() {
    stop();
}

bool XMLRPCServer::initialize() {
    try {
        // Inicializar logger
        logger_ = std::make_shared<Logger>(log_directory_);
        if (!logger_->initialize()) {
            std::cerr << "Error: No se pudo inicializar el logger" << std::endl;
            return false;
        }
        
        // Inicializar base de datos
        auto db_manager = std::make_shared<DatabaseManager>("robot3df.db");
        if (!db_manager->connect() || !db_manager->initializeTables()) {
            logger_->logError("SERVER", "Error inicializando base de datos");
            return false;
        }
        
        // Inicializar gestor de usuarios
        user_manager_ = std::make_shared<UserManager>(db_manager);
        if (!user_manager_->initialize()) {
            logger_->logError("SERVER", "Error inicializando gestor de usuarios");
            return false;
        }
        
        // Inicializar controlador del robot
        robot_controller_ = std::make_shared<RobotController>();
        if (!robot_controller_->initialize()) {
            logger_->logError("SERVER", "Error inicializando controlador del robot");
            return false;
        }
        
        // Registrar métodos XML-RPC
        registerMethods();
        
        logger_->logInfo("SERVER", "Servidor XML-RPC inicializado correctamente");
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Error inicializando servidor: " << e.what() << std::endl;
        return false;
    }
}

void XMLRPCServer::registerMethods() {
    // Registrar métodos XML-RPC
    registry_->addMethod("authenticate", 
        new AuthenticateMethod(robot_controller_, user_manager_, logger_));
    
    registry_->addMethod("robot.getStatus", 
        new GetStatusMethod(robot_controller_, user_manager_, logger_));
    
    registry_->addMethod("robot.connect", 
        new RobotConnectMethod(robot_controller_, user_manager_, logger_));
    
    registry_->addMethod("robot.enableMotors", 
        new EnableMotorsMethod(robot_controller_, user_manager_, logger_));
    
    registry_->addMethod("robot.moveTo", 
        new MoveToMethod(robot_controller_, user_manager_, logger_));
    
    // TODO: Agregar más métodos según se implementen
    
    logger_->logInfo("SERVER", "Métodos XML-RPC registrados");
}

bool XMLRPCServer::start() {
    try {
        // Crear servidor Abyss
        xmlrpc_c::serverAbyss::constrOpt opt;
        opt.registryP(registry_.get());
        opt.portNumber(port_);
        
        server_ = std::make_unique<xmlrpc_c::serverAbyss>(opt);
        
        // Iniciar en thread separado
        running_ = true;
        server_thread_ = std::thread(&XMLRPCServer::runServer, this);
        
        // Dar tiempo al servidor para iniciar
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        return running_;
        
    } catch (const std::exception& e) {
        logger_->logError("SERVER", "Error iniciando servidor: " + std::string(e.what()));
        running_ = false;
        return false;
    }
}

void XMLRPCServer::runServer() {
    try {
        logger_->logInfo("SERVER", "Servidor XML-RPC iniciado en puerto " + std::to_string(port_));
        server_->run();
        
    } catch (const std::exception& e) {
        logger_->logError("SERVER", "Error ejecutando servidor: " + std::string(e.what()));
        running_ = false;
    }
}

void XMLRPCServer::stop() {
    if (running_) {
        running_ = false;
        
        if (server_) {
            // TODO: Implementar shutdown graceful del servidor Abyss
        }
        
        if (server_thread_.joinable()) {
            server_thread_.join();
        }
        
        if (robot_controller_) {
            robot_controller_->shutdown();
        }
        
        if (logger_) {
            logger_->logInfo("SERVER", "Servidor XML-RPC detenido");
            logger_->close();
        }
    }
}

} // namespace Robot3DF