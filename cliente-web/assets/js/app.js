/**
 * Aplicación principal del cliente web Robot 3DF
 * Coordina la autenticación, control del robot y gestión de UI
 */

import AuthManager from './modules/auth-manager.js';
import RobotController from './modules/robot-controller.js';
import UIManager from './modules/ui-manager.js';

class Robot3DFApp {
    constructor() {
        this.authManager = new AuthManager();
        this.robotController = null;
        this.uiManager = new UIManager();
        
        this.initialize();
    }

    /**
     * Inicializa la aplicación
     */
    async initialize() {
        console.log('Inicializando Robot 3DF Cliente Web...');
        
        try {
            // Configurar event listeners
            this.setupEventListeners();
            
            // Verificar si hay una sesión activa
            const hasActiveSession = await this.authManager.checkSession();
            
            if (hasActiveSession) {
                // Restaurar sesión existente
                console.log('Restaurando sesión existente...');
                await this.handleSuccessfulLogin();
            } else {
                // Mostrar pantalla de login
                this.uiManager.showLogin();
            }
            
            console.log('Aplicación inicializada correctamente');
            
        } catch (error) {
            console.error('Error inicializando aplicación:', error);
            this.uiManager.showNotification('Error al inicializar la aplicación', 'error');
            this.uiManager.showLogin();
        }
    }

    /**
     * Configura los event listeners globales
     */
    setupEventListeners() {
        // Eventos de autenticación
        document.addEventListener('userLogin', this.handleLoginAttempt.bind(this));
        document.addEventListener('userLogout', this.handleLogout.bind(this));
        
        // Eventos de ventana
        window.addEventListener('beforeunload', this.handleBeforeUnload.bind(this));
        window.addEventListener('online', this.handleOnline.bind(this));
        window.addEventListener('offline', this.handleOffline.bind(this));
        
        // Configurar renovación automática de sesión
        this.authManager.setupSessionRenewal();
        
        // Hacer UIManager disponible globalmente para notificaciones de sesión
        window.UIManager = this.uiManager;
    }

    /**
     * Maneja intentos de login
     */
    async handleLoginAttempt(event) {
        const { username, password, serverUrl } = event.detail;
        
        try {
            console.log(`Intentando login para usuario: ${username}`);
            
            const loginResult = await this.authManager.login(username, password, serverUrl);
            
            if (loginResult.success) {
                await this.handleSuccessfulLogin();
            } else {
                this.uiManager.showLoginError(loginResult.message);
            }
            
        } catch (error) {
            console.error('Login attempt failed:', error);
            this.uiManager.showLoginError('Error de conexión con el servidor');
        } finally {
            this.uiManager.showLoginLoading(false);
        }
    }

    /**
     * Maneja un login exitoso
     */
    async handleSuccessfulLogin() {
        try {
            const user = this.authManager.getCurrentUser();
            const client = this.authManager.getClient();
            
            if (!user || !client) {
                throw new Error('Datos de sesión inválidos');
            }

            // Inicializar controlador del robot
            this.robotController = new RobotController(client);
            const initResult = await this.robotController.initialize();
            
            if (!initResult.success) {
                console.warn('Robot controller initialization warning:', initResult.message);
            }

            // Configurar UI Manager con el controlador del robot
            this.uiManager.setRobotController(this.robotController);
            
            // Configurar listeners del controlador del robot
            this.setupRobotEventListeners();
            
            // Mostrar aplicación principal
            this.uiManager.showMainApp(user);
            
            console.log('Login exitoso, aplicación lista');
            
        } catch (error) {
            console.error('Error after successful login:', error);
            this.uiManager.showNotification('Error al inicializar la aplicación', 'error');
            this.handleLogout();
        }
    }

    /**
     * Configura event listeners del controlador del robot
     */
    setupRobotEventListeners() {
        if (!this.robotController) return;

        // Eventos de conexión
        this.robotController.on('connectionLost', (error) => {
            this.uiManager.showNotification('Se perdió la conexión con el robot', 'warning');
            console.warn('Robot connection lost:', error);
        });

        this.robotController.on('robotConnected', () => {
            this.uiManager.showNotification('Robot conectado exitosamente', 'success');
        });

        this.robotController.on('robotDisconnected', () => {
            this.uiManager.showNotification('Robot desconectado', 'info');
        });

        // Eventos de motores
        this.robotController.on('motorsEnabled', () => {
            this.uiManager.showNotification('Motores habilitados', 'success');
        });

        this.robotController.on('motorsDisabled', () => {
            this.uiManager.showNotification('Motores deshabilitados', 'info');
        });

        // Eventos de efector
        this.robotController.on('effectorActivated', () => {
            this.uiManager.showNotification('Efector final activado', 'info');
        });

        this.robotController.on('effectorDeactivated', () => {
            this.uiManager.showNotification('Efector final desactivado', 'info');
        });

        // Eventos de movimiento
        this.robotController.on('movementStarted', (target) => {
            this.uiManager.showNotification(
                `Iniciando movimiento a X:${target.x}, Y:${target.y}, Z:${target.z}`, 
                'info'
            );
        });

        this.robotController.on('movementCompleted', (position) => {
            this.uiManager.showNotification('Movimiento completado', 'success');
        });

        // Eventos de modo de trabajo
        this.robotController.on('workModeChanged', (modeInfo) => {
            this.uiManager.showNotification(
                `Modo cambiado: ${modeInfo.mode} (${modeInfo.coordinateSystem})`, 
                'info'
            );
        });

        // Eventos de ejecución de archivos
        this.robotController.on('fileExecutionStarted', (filename) => {
            this.uiManager.showNotification(`Ejecutando archivo: ${filename}`, 'info');
        });
    }

    /**
     * Maneja el logout
     */
    handleLogout() {
        try {
            // Detener controlador del robot
            if (this.robotController) {
                this.robotController.shutdown();
                this.robotController = null;
            }

            // Cerrar sesión
            this.authManager.logout();
            
            // Mostrar pantalla de login
            this.uiManager.showLogin();
            
            console.log('Logout completado');
            
        } catch (error) {
            console.error('Error during logout:', error);
            // Forzar logout incluso si hay errores
            this.uiManager.showLogin();
        }
    }

    /**
     * Maneja el evento beforeunload (cierre de ventana/tab)
     */
    handleBeforeUnload(event) {
        if (this.robotController) {
            this.robotController.shutdown();
        }
        
        // Guardar estado si es necesario
        // No mostrar confirmación a menos que haya operaciones críticas en progreso
    }

    /**
     * Maneja cuando la conexión vuelve
     */
    handleOnline() {
        console.log('Conexión de red restaurada');
        this.uiManager.showNotification('Conexión de red restaurada', 'success');
        
        // Intentar reconectar si hay sesión activa
        if (this.authManager.getCurrentUser()) {
            this.reconnectAfterOffline();
        }
    }

    /**
     * Maneja cuando se pierde la conexión
     */
    handleOffline() {
        console.log('Conexión de red perdida');
        this.uiManager.showNotification('Sin conexión de red', 'warning');
    }

    /**
     * Intenta reconectar después de estar offline
     */
    async reconnectAfterOffline() {
        try {
            if (this.robotController) {
                await this.robotController.updateStatus();
                this.uiManager.showNotification('Reconectado al servidor del robot', 'success');
            }
        } catch (error) {
            console.error('Reconnection failed:', error);
            this.uiManager.showNotification('Error al reconectar con el servidor', 'error');
        }
    }

    /**
     * Obtiene información de la aplicación
     */
    getAppInfo() {
        return {
            version: '1.0.0',
            name: 'Robot 3DF Web Client',
            currentUser: this.authManager.getCurrentUser(),
            robotStatus: this.robotController ? this.robotController.getStatus() : null,
            isOnline: navigator.onLine
        };
    }

    /**
     * Método de utilidad para debugging
     */
    debug() {
        return {
            app: this,
            auth: this.authManager,
            robot: this.robotController,
            ui: this.uiManager,
            info: this.getAppInfo()
        };
    }
}

// Inicializar aplicación cuando el DOM esté listo
document.addEventListener('DOMContentLoaded', () => {
    console.log('DOM loaded, starting Robot 3DF application...');
    
    // Crear instancia global de la aplicación
    window.Robot3DFApp = new Robot3DFApp();
    
    // Exponer debug helper en desarrollo
    if (window.location.hostname === 'localhost' || window.location.hostname === '127.0.0.1') {
        window.debugRobot = () => window.Robot3DFApp.debug();
        console.log('Debug helper available: window.debugRobot()');
    }
});

// Manejar errores no capturados
window.addEventListener('error', (event) => {
    console.error('Unhandled error:', event.error);
    
    if (window.Robot3DFApp && window.Robot3DFApp.uiManager) {
        window.Robot3DFApp.uiManager.showNotification(
            'Error inesperado en la aplicación', 
            'error'
        );
    }
});

// Manejar promesas rechazadas no capturadas
window.addEventListener('unhandledrejection', (event) => {
    console.error('Unhandled promise rejection:', event.reason);
    
    if (window.Robot3DFApp && window.Robot3DFApp.uiManager) {
        window.Robot3DFApp.uiManager.showNotification(
            'Error de comunicación no manejado', 
            'error'
        );
    }
});

export default Robot3DFApp;