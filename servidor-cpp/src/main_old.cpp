#include <iostream>
#include <memory>
#include <signal.h>
#include <csignal>
#include <thread>
#include <chrono>

#include "xml_rpc_server.h"

// Variable global para el servidor (para manejo de señales)
std::unique_ptr<Robot3DF::XMLRPCServer> g_server;

// Manejador de señales para cierre limpio
void signalHandler(int signal) {
    std::cout << "\n[MAIN] Recibida señal " << signal << ", cerrando servidor..." << std::endl;
    
    if (g_server && g_server->isRunning()) {
        g_server->stop();
    }
    
    std::cout << "[MAIN] Servidor cerrado correctamente." << std::endl;
    exit(0);
}

void printBanner() {
    std::cout << "================================================" << std::endl;
    std::cout << "          ROBOT 3DF - SERVIDOR XML-RPC         " << std::endl;
    std::cout << "          Proyecto Integrador 2025             " << std::endl;
    std::cout << "================================================" << std::endl;
    std::cout << "Configuración:" << std::endl;
    std::cout << "  - Puerto: 8080" << std::endl;
    std::cout << "  - Protocolo: XML-RPC sobre HTTP" << std::endl;
    std::cout << "  - Base de datos: SQLite (robot3df.db)" << std::endl;
    std::cout << "  - Logs: directorio logs/" << std::endl;
    std::cout << "================================================" << std::endl;
}

void printUsage(const char* program_name) {
    std::cout << "Uso: " << program_name << " [opciones]" << std::endl;
    std::cout << "Opciones:" << std::endl;
    std::cout << "  -h, --help           Mostrar esta ayuda" << std::endl;
    std::cout << "  -p, --port <puerto>  Puerto del servidor (por defecto: 8080)" << std::endl;
    std::cout << "  -l, --logs <dir>     Directorio de logs (por defecto: logs)" << std::endl;
    std::cout << "  -v, --version        Mostrar versión" << std::endl;
    std::cout << std::endl;
    std::cout << "Ejemplos:" << std::endl;
    std::cout << "  " << program_name << "                    # Servidor en puerto 8080" << std::endl;
    std::cout << "  " << program_name << " -p 9090            # Servidor en puerto 9090" << std::endl;
    std::cout << "  " << program_name << " -l /var/log/robot  # Logs en directorio personalizado" << std::endl;
}

void printVersion() {
    std::cout << "Robot 3DF Server v1.0.0" << std::endl;
    std::cout << "Compilado: " << __DATE__ << " " << __TIME__ << std::endl;
    std::cout << "C++ Standard: " << __cplusplus << std::endl;
}

int main(int argc, char* argv[]) {
    // Configuración por defecto
    int port = 8080;
    std::string log_directory = "logs";
    
    // Parsear argumentos de línea de comandos
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        else if (arg == "-v" || arg == "--version") {
            printVersion();
            return 0;
        }
        else if (arg == "-p" || arg == "--port") {
            if (i + 1 < argc) {
                try {
                    port = std::stoi(argv[++i]);
                    if (port <= 0 || port > 65535) {
                        std::cerr << "Error: Puerto debe estar entre 1 y 65535" << std::endl;
                        return 1;
                    }
                } catch (const std::exception& e) {
                    std::cerr << "Error: Puerto inválido: " << argv[i] << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: Opción -p requiere un valor" << std::endl;
                return 1;
            }
        }
        else if (arg == "-l" || arg == "--logs") {
            if (i + 1 < argc) {
                log_directory = argv[++i];
            } else {
                std::cerr << "Error: Opción -l requiere un valor" << std::endl;
                return 1;
            }
        }
        else {
            std::cerr << "Error: Opción desconocida: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    // Mostrar banner
    printBanner();
    
    try {
        // Configurar manejador de señales
        signal(SIGINT, signalHandler);   // Ctrl+C
        signal(SIGTERM, signalHandler);  // Terminación
        #ifdef SIGQUIT
        signal(SIGQUIT, signalHandler);  // Quit
        #endif
        
        // Crear servidor
        std::cout << "[MAIN] Creando servidor XML-RPC..." << std::endl;
        g_server = std::make_unique<Robot3DF::XMLRPCServer>(port, log_directory);
        
        // Inicializar servidor
        std::cout << "[MAIN] Inicializando componentes..." << std::endl;
        if (!g_server->initialize()) {
            std::cerr << "[ERROR] Fallo al inicializar el servidor" << std::endl;
            return 1;
        }
        
        // Iniciar servidor
        std::cout << "[MAIN] Iniciando servidor en puerto " << port << "..." << std::endl;
        if (!g_server->start()) {
            std::cerr << "[ERROR] Fallo al iniciar el servidor" << std::endl;
            return 1;
        }
        
        std::cout << "[MAIN] ¡Servidor iniciado correctamente!" << std::endl;
        std::cout << "[MAIN] Servidor disponible en: http://localhost:" << port << std::endl;
        std::cout << "[MAIN] Presiona Ctrl+C para detener el servidor..." << std::endl;
        
        // Log del inicio del servidor
        auto logger = g_server->getLogger();
        if (logger) {
            logger->logInfo("MAIN", "Servidor XML-RPC iniciado en puerto " + std::to_string(port));
        }
        
        // Mostrar información sobre usuarios por defecto
        auto user_manager = g_server->getUserManager();
        if (user_manager) {
            std::cout << "\n[INFO] Usuarios disponibles:" << std::endl;
            std::cout << "  - admin / admin (Administrador)" << std::endl;
            std::cout << "  - user1 / user1 (Usuario normal)" << std::endl;
            std::cout << "  - operator / operator (Usuario normal)" << std::endl;
        }
        
        std::cout << "\n[INFO] Métodos XML-RPC disponibles:" << std::endl;
        std::cout << "  - authenticate(username, password)" << std::endl;
        std::cout << "  - robot.connect(token)" << std::endl;
        std::cout << "  - robot.disconnect(token)" << std::endl;
        std::cout << "  - robot.enableMotors(token)" << std::endl;
        std::cout << "  - robot.disableMotors(token)" << std::endl;
        std::cout << "  - robot.moveTo(token, x, y, z, velocity?)" << std::endl;
        std::cout << "  - robot.moveHome(token)" << std::endl;
        std::cout << "  - robot.getStatus(token)" << std::endl;
        std::cout << "  - robot.activateEffector(token)" << std::endl;
        std::cout << "  - robot.deactivateEffector(token)" << std::endl;
        
        // Mantener el servidor corriendo
        while (g_server->isRunning()) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] Excepción no manejada: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "[ERROR] Excepción desconocida" << std::endl;
        return 1;
    }
    
    std::cout << "[MAIN] Finalizando servidor..." << std::endl;
    return 0;
}