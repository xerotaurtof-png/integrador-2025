/**
 * Gestor de autenticación y sesión de usuario
 * Maneja el login, logout y persistencia de la sesión
 */

import XMLRPCClient from './xmlrpc-client.js';

class AuthManager {
    constructor() {
        this.client = null;
        this.currentUser = null;
        this.userPrivileges = null;
        this.sessionTimeout = null;
    }

    /**
     * Intenta autenticar al usuario
     */
    async login(username, password, serverUrl) {
        try {
            // Crear cliente RPC
            this.client = new XMLRPCClient(serverUrl);
            
            // Intentar autenticación
            const authResult = await this.client.authenticate(username, password);
            
            if (authResult.success) {
                // Guardar información de sesión
                this.currentUser = {
                    username: username,
                    privileges: authResult.privileges,
                    isAdmin: authResult.privileges === 'admin'
                };
                
                this.client.sessionToken = authResult.sessionToken;
                
                // Guardar en localStorage para persistencia
                this.saveSession(serverUrl, authResult.sessionToken);
                
                // Configurar timeout de sesión
                this.setupSessionTimeout();
                
                return {
                    success: true,
                    user: this.currentUser
                };
            } else {
                throw new Error(authResult.message || 'Credenciales inválidas');
            }
            
        } catch (error) {
            console.error('Login failed:', error);
            return {
                success: false,
                message: error.message
            };
        }
    }

    /**
     * Cierra la sesión actual
     */
    logout() {
        // Limpiar timeout de sesión
        if (this.sessionTimeout) {
            clearTimeout(this.sessionTimeout);
            this.sessionTimeout = null;
        }

        // Limpiar datos de sesión
        this.currentUser = null;
        this.userPrivileges = null;
        
        if (this.client) {
            this.client.sessionToken = null;
        }

        // Limpiar localStorage
        this.clearSession();

        return true;
    }

    /**
     * Verifica si hay una sesión activa válida
     */
    async checkSession() {
        const savedSession = this.loadSession();
        
        if (!savedSession) {
            return false;
        }

        try {
            // Recrear cliente con datos guardados
            this.client = new XMLRPCClient(savedSession.serverUrl);
            this.client.sessionToken = savedSession.sessionToken;
            
            // Verificar si la sesión sigue siendo válida
            const status = await this.client.getRobotStatus();
            
            if (status.success) {
                // Restaurar información de usuario
                this.currentUser = savedSession.user;
                this.setupSessionTimeout();
                return true;
            } else {
                // Sesión inválida, limpiar
                this.clearSession();
                return false;
            }
            
        } catch (error) {
            console.error('Session validation failed:', error);
            this.clearSession();
            return false;
        }
    }

    /**
     * Guarda la sesión en localStorage
     */
    saveSession(serverUrl, sessionToken) {
        const sessionData = {
            serverUrl: serverUrl,
            sessionToken: sessionToken,
            user: this.currentUser,
            timestamp: Date.now()
        };
        
        localStorage.setItem('robot3df_session', JSON.stringify(sessionData));
    }

    /**
     * Carga la sesión desde localStorage
     */
    loadSession() {
        try {
            const sessionData = localStorage.getItem('robot3df_session');
            if (!sessionData) {
                return null;
            }

            const parsed = JSON.parse(sessionData);
            
            // Verificar que la sesión no haya expirado (24 horas)
            const maxAge = 24 * 60 * 60 * 1000; // 24 horas en milisegundos
            if (Date.now() - parsed.timestamp > maxAge) {
                this.clearSession();
                return null;
            }

            return parsed;
            
        } catch (error) {
            console.error('Error loading session:', error);
            this.clearSession();
            return null;
        }
    }

    /**
     * Limpia la sesión guardada
     */
    clearSession() {
        localStorage.removeItem('robot3df_session');
    }

    /**
     * Configura el timeout automático de sesión
     */
    setupSessionTimeout() {
        // Limpiar timeout existente
        if (this.sessionTimeout) {
            clearTimeout(this.sessionTimeout);
        }

        // Configurar nuevo timeout (2 horas)
        const timeoutDuration = 2 * 60 * 60 * 1000; // 2 horas
        this.sessionTimeout = setTimeout(() => {
            this.logout();
            this.showSessionExpiredMessage();
        }, timeoutDuration);
    }

    /**
     * Muestra mensaje de sesión expirada
     */
    showSessionExpiredMessage() {
        // Implementar notificación de sesión expirada
        if (typeof window !== 'undefined' && window.UIManager) {
            window.UIManager.showNotification('Sesión expirada. Por favor, inicie sesión nuevamente.', 'warning');
            window.UIManager.showLogin();
        }
    }

    /**
     * Verifica si el usuario actual es administrador
     */
    isAdmin() {
        return this.currentUser && this.currentUser.isAdmin;
    }

    /**
     * Verifica si el usuario tiene un privilegio específico
     */
    hasPrivilege(privilege) {
        if (!this.currentUser) {
            return false;
        }

        // Admin tiene todos los privilegios
        if (this.currentUser.isAdmin) {
            return true;
        }

        // Verificar privilegio específico
        return this.currentUser.privileges === privilege || 
               (Array.isArray(this.currentUser.privileges) && 
                this.currentUser.privileges.includes(privilege));
    }

    /**
     * Obtiene información del usuario actual
     */
    getCurrentUser() {
        return this.currentUser;
    }

    /**
     * Obtiene el cliente RPC actual
     */
    getClient() {
        return this.client;
    }

    /**
     * Renueva el token de sesión
     */
    async refreshSession() {
        if (!this.client || !this.client.sessionToken) {
            return false;
        }

        try {
            // Hacer una llamada simple para verificar/renovar el token
            await this.client.getRobotStatus();
            
            // Actualizar timestamp de sesión
            const savedSession = this.loadSession();
            if (savedSession) {
                savedSession.timestamp = Date.now();
                localStorage.setItem('robot3df_session', JSON.stringify(savedSession));
            }

            return true;
        } catch (error) {
            console.error('Session refresh failed:', error);
            return false;
        }
    }

    /**
     * Configura renovación automática de sesión
     */
    setupSessionRenewal() {
        // Renovar sesión cada 30 minutos
        setInterval(async () => {
            if (this.currentUser) {
                const renewed = await this.refreshSession();
                if (!renewed) {
                    console.warn('Failed to renew session');
                }
            }
        }, 30 * 60 * 1000); // 30 minutos
    }
}

export default AuthManager;