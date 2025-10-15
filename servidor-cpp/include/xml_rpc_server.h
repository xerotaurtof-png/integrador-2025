#ifndef XML_RPC_SERVER_H
#define XML_RPC_SERVER_H

#include <xmlrpc-c/base.hpp>
#include <xmlrpc-c/registry.hpp>
#include <xmlrpc-c/server_abyss.hpp>
#include <memory>
#include <thread>
#include <atomic>

#include "domain_objects.h"
#include "robot_controller.h"
#include "user_manager.h"
#include "logger.h"

namespace Robot3DF {

// Clase base para métodos XML-RPC
class XMLRPCMethod : public xmlrpc_c::method {
protected:
    std::shared_ptr<RobotController> robot_controller_;
    std::shared_ptr<UserManager> user_manager_;
    std::shared_ptr<Logger> logger_;
    
public:
    XMLRPCMethod(std::shared_ptr<RobotController> robot_ctrl,
                 std::shared_ptr<UserManager> user_mgr,
                 std::shared_ptr<Logger> logger)
        : robot_controller_(robot_ctrl), user_manager_(user_mgr), logger_(logger) {}
    
protected:
    bool validateSession(const std::string& token, std::string& user_id);
    bool requireAdmin(const std::string& token);
    std::string getClientIP();
    void logRequest(const std::string& method, const std::string& user_id, 
                   const std::string& details = "");
};

// Métodos XML-RPC específicos

// Autenticación
class AuthenticateMethod : public XMLRPCMethod {
public:
    AuthenticateMethod(std::shared_ptr<RobotController> robot_ctrl,
                      std::shared_ptr<UserManager> user_mgr,
                      std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

// Control de conexión del robot
class RobotConnectMethod : public XMLRPCMethod {
public:
    RobotConnectMethod(std::shared_ptr<RobotController> robot_ctrl,
                      std::shared_ptr<UserManager> user_mgr,
                      std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

class RobotDisconnectMethod : public XMLRPCMethod {
public:
    RobotDisconnectMethod(std::shared_ptr<RobotController> robot_ctrl,
                         std::shared_ptr<UserManager> user_mgr,
                         std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

// Control de motores
class EnableMotorsMethod : public XMLRPCMethod {
public:
    EnableMotorsMethod(std::shared_ptr<RobotController> robot_ctrl,
                      std::shared_ptr<UserManager> user_mgr,
                      std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

class DisableMotorsMethod : public XMLRPCMethod {
public:
    DisableMotorsMethod(std::shared_ptr<RobotController> robot_ctrl,
                       std::shared_ptr<UserManager> user_mgr,
                       std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

// Movimiento
class MoveToMethod : public XMLRPCMethod {
public:
    MoveToMethod(std::shared_ptr<RobotController> robot_ctrl,
                std::shared_ptr<UserManager> user_mgr,
                std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

class MoveHomeMethod : public XMLRPCMethod {
public:
    MoveHomeMethod(std::shared_ptr<RobotController> robot_ctrl,
                  std::shared_ptr<UserManager> user_mgr,
                  std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

// Estado del robot
class GetStatusMethod : public XMLRPCMethod {
public:
    GetStatusMethod(std::shared_ptr<RobotController> robot_ctrl,
                   std::shared_ptr<UserManager> user_mgr,
                   std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

// Efector final
class ActivateEffectorMethod : public XMLRPCMethod {
public:
    ActivateEffectorMethod(std::shared_ptr<RobotController> robot_ctrl,
                          std::shared_ptr<UserManager> user_mgr,
                          std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

class DeactivateEffectorMethod : public XMLRPCMethod {
public:
    DeactivateEffectorMethod(std::shared_ptr<RobotController> robot_ctrl,
                            std::shared_ptr<UserManager> user_mgr,
                            std::shared_ptr<Logger> logger)
        : XMLRPCMethod(robot_ctrl, user_mgr, logger) {}
    
    void execute(xmlrpc_c::paramList const& paramList,
                xmlrpc_c::value* const retvalP);
};

// Servidor XML-RPC principal
class XMLRPCServer {
private:
    std::unique_ptr<xmlrpc_c::serverAbyss> server_;
    std::unique_ptr<xmlrpc_c::registry> registry_;
    
    std::shared_ptr<RobotController> robot_controller_;
    std::shared_ptr<UserManager> user_manager_;
    std::shared_ptr<Logger> logger_;
    
    std::atomic<bool> running_;
    std::thread server_thread_;
    
    int port_;
    std::string log_directory_;
    
public:
    XMLRPCServer(int port = 8080, const std::string& log_dir = "logs");
    ~XMLRPCServer();
    
    bool initialize();
    bool start();
    void stop();
    bool isRunning() const { return running_; }
    
    // Acceso a componentes
    std::shared_ptr<RobotController> getRobotController() { return robot_controller_; }
    std::shared_ptr<UserManager> getUserManager() { return user_manager_; }
    std::shared_ptr<Logger> getLogger() { return logger_; }

private:
    void registerMethods();
    void runServer();
    xmlrpc_c::value createSuccessResponse(const std::string& message, 
                                         const std::map<std::string, std::string>& data = {});
    xmlrpc_c::value createErrorResponse(const std::string& message);
    
    // Helper para convertir CommandResult a xmlrpc_c::value
    xmlrpc_c::value commandResultToXMLRPC(const CommandResult& result);
};

} // namespace Robot3DF

#endif // XML_RPC_SERVER_H