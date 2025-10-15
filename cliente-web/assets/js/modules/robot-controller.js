/**
 * Controlador principal del robot
 * Maneja la lógica de negocio y estado del robot
 */

class RobotController {
    constructor(rpcClient) {
        this.client = rpcClient;
        this.robotStatus = {
            connected: false,
            motorsEnabled: false,
            position: { x: 0, y: 0, z: 0 },
            effectorActive: false,
            workMode: 'manual',
            coordinateSystem: 'absolute',
            isMoving: false,
            lastCommand: null,
            commandHistory: []
        };
        
        this.statusUpdateInterval = null;
        this.eventListeners = new Map();
        this.maxCommandHistory = 100;
    }

    /**
     * Inicializa el controlador del robot
     */
    async initialize() {
        try {
            // Obtener estado inicial
            await this.updateStatus();
            
            // Configurar actualización periódica del estado
            this.startStatusUpdates();
            
            return { success: true };
        } catch (error) {
            console.error('Robot controller initialization failed:', error);
            return { success: false, message: error.message };
        }
    }

    /**
     * Detiene el controlador del robot
     */
    shutdown() {
        if (this.statusUpdateInterval) {
            clearInterval(this.statusUpdateInterval);
            this.statusUpdateInterval = null;
        }
    }

    /**
     * Actualiza el estado del robot desde el servidor
     */
    async updateStatus() {
        try {
            const response = await this.client.getRobotStatus();
            
            if (response.success) {
                const oldStatus = { ...this.robotStatus };
                
                this.robotStatus = {
                    ...this.robotStatus,
                    connected: response.data.connected,
                    motorsEnabled: response.data.motorsEnabled,
                    position: response.data.position,
                    effectorActive: response.data.effectorActive,
                    workMode: response.data.workMode || 'manual',
                    coordinateSystem: response.data.coordinateSystem || 'absolute',
                    isMoving: response.data.isMoving || false
                };

                // Emitir eventos de cambio de estado
                this.emitStatusChanges(oldStatus, this.robotStatus);
                
                return this.robotStatus;
            } else {
                throw new Error(response.message || 'Failed to get robot status');
            }
            
        } catch (error) {
            console.error('Status update failed:', error);
            this.robotStatus.connected = false;
            this.emit('connectionLost', error);
            throw error;
        }
    }

    /**
     * Conectar al robot
     */
    async connectRobot() {
        try {
            const response = await this.client.connectRobot();
            
            if (response.success) {
                await this.updateStatus();
                this.addCommandToHistory('CONNECT', 'Robot conectado exitosamente');
                this.emit('robotConnected');
                return { success: true, message: 'Robot conectado' };
            } else {
                throw new Error(response.message || 'Failed to connect robot');
            }
            
        } catch (error) {
            this.addCommandToHistory('CONNECT', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Desconectar del robot
     */
    async disconnectRobot() {
        try {
            const response = await this.client.disconnectRobot();
            
            if (response.success) {
                await this.updateStatus();
                this.addCommandToHistory('DISCONNECT', 'Robot desconectado exitosamente');
                this.emit('robotDisconnected');
                return { success: true, message: 'Robot desconectado' };
            } else {
                throw new Error(response.message || 'Failed to disconnect robot');
            }
            
        } catch (error) {
            this.addCommandToHistory('DISCONNECT', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Habilitar motores del robot
     */
    async enableMotors() {
        try {
            const response = await this.client.enableMotors();
            
            if (response.success) {
                await this.updateStatus();
                this.addCommandToHistory('ENABLE_MOTORS', 'Motores habilitados');
                this.emit('motorsEnabled');
                return { success: true, message: 'Motores habilitados' };
            } else {
                throw new Error(response.message || 'Failed to enable motors');
            }
            
        } catch (error) {
            this.addCommandToHistory('ENABLE_MOTORS', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Deshabilitar motores del robot
     */
    async disableMotors() {
        try {
            const response = await this.client.disableMotors();
            
            if (response.success) {
                await this.updateStatus();
                this.addCommandToHistory('DISABLE_MOTORS', 'Motores deshabilitados');
                this.emit('motorsDisabled');
                return { success: true, message: 'Motores deshabilitados' };
            } else {
                throw new Error(response.message || 'Failed to disable motors');
            }
            
        } catch (error) {
            this.addCommandToHistory('DISABLE_MOTORS', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Mover robot a posición específica
     */
    async moveToPosition(x, y, z, velocity = null) {
        try {
            // Validar límites de movimiento
            const validation = this.validatePosition(x, y, z);
            if (!validation.valid) {
                throw new Error(validation.message);
            }

            const response = await this.client.moveToPosition(x, y, z, velocity);
            
            if (response.success) {
                const velocityText = velocity ? ` a ${velocity} mm/s` : '';
                this.addCommandToHistory('MOVE_TO', 
                    `Movimiento a X:${x}, Y:${y}, Z:${z}${velocityText}`);
                
                this.robotStatus.isMoving = true;
                this.emit('movementStarted', { x, y, z, velocity });
                
                // Actualizar posición cuando termine el movimiento
                setTimeout(async () => {
                    await this.updateStatus();
                    this.emit('movementCompleted', this.robotStatus.position);
                }, 1000);
                
                return { success: true, message: `Moviendo a posición X:${x}, Y:${y}, Z:${z}` };
            } else {
                throw new Error(response.message || 'Movement failed');
            }
            
        } catch (error) {
            this.addCommandToHistory('MOVE_TO', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Mover robot a posición de origen
     */
    async moveToHome() {
        try {
            const response = await this.client.moveToHome();
            
            if (response.success) {
                this.addCommandToHistory('MOVE_HOME', 'Movimiento a posición de origen');
                this.robotStatus.isMoving = true;
                this.emit('movementStarted', { x: 0, y: 0, z: 0 });
                
                setTimeout(async () => {
                    await this.updateStatus();
                    this.emit('movementCompleted', this.robotStatus.position);
                }, 1000);
                
                return { success: true, message: 'Moviendo a posición de origen' };
            } else {
                throw new Error(response.message || 'Home movement failed');
            }
            
        } catch (error) {
            this.addCommandToHistory('MOVE_HOME', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Activar efector final
     */
    async activateEffector() {
        try {
            const response = await this.client.activateEffector();
            
            if (response.success) {
                await this.updateStatus();
                this.addCommandToHistory('EFFECTOR_ON', 'Efector final activado');
                this.emit('effectorActivated');
                return { success: true, message: 'Efector final activado' };
            } else {
                throw new Error(response.message || 'Failed to activate effector');
            }
            
        } catch (error) {
            this.addCommandToHistory('EFFECTOR_ON', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Desactivar efector final
     */
    async deactivateEffector() {
        try {
            const response = await this.client.deactivateEffector();
            
            if (response.success) {
                await this.updateStatus();
                this.addCommandToHistory('EFFECTOR_OFF', 'Efector final desactivado');
                this.emit('effectorDeactivated');
                return { success: true, message: 'Efector final desactivado' };
            } else {
                throw new Error(response.message || 'Failed to deactivate effector');
            }
            
        } catch (error) {
            this.addCommandToHistory('EFFECTOR_OFF', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Establecer modo de trabajo
     */
    async setWorkMode(mode, coordinateSystem = null) {
        try {
            const currentCoordSys = coordinateSystem || this.robotStatus.coordinateSystem;
            const response = await this.client.setWorkMode(mode, currentCoordSys);
            
            if (response.success) {
                this.robotStatus.workMode = mode;
                this.robotStatus.coordinateSystem = currentCoordSys;
                
                this.addCommandToHistory('SET_MODE', 
                    `Modo: ${mode}, Sistema: ${currentCoordSys}`);
                this.emit('workModeChanged', { mode, coordinateSystem: currentCoordSys });
                
                return { success: true, message: `Modo establecido: ${mode}` };
            } else {
                throw new Error(response.message || 'Failed to set work mode');
            }
            
        } catch (error) {
            this.addCommandToHistory('SET_MODE', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Ejecutar archivo G-Code
     */
    async executeGCodeFile(filename) {
        try {
            const response = await this.client.executeGCodeFile(filename);
            
            if (response.success) {
                this.addCommandToHistory('EXECUTE_FILE', `Ejecutando archivo: ${filename}`);
                this.emit('fileExecutionStarted', filename);
                return { success: true, message: `Ejecutando archivo: ${filename}` };
            } else {
                throw new Error(response.message || 'File execution failed');
            }
            
        } catch (error) {
            this.addCommandToHistory('EXECUTE_FILE', `Error: ${error.message}`, false);
            throw error;
        }
    }

    /**
     * Validar posición dentro de los límites del robot
     */
    validatePosition(x, y, z) {
        // Límites del robot (estos deberían venir de la configuración)
        const limits = {
            x: { min: -500, max: 500 },
            y: { min: -500, max: 500 },
            z: { min: 0, max: 400 }
        };

        if (x < limits.x.min || x > limits.x.max) {
            return { valid: false, message: `X debe estar entre ${limits.x.min} y ${limits.x.max} mm` };
        }
        
        if (y < limits.y.min || y > limits.y.max) {
            return { valid: false, message: `Y debe estar entre ${limits.y.min} y ${limits.y.max} mm` };
        }
        
        if (z < limits.z.min || z > limits.z.max) {
            return { valid: false, message: `Z debe estar entre ${limits.z.min} y ${limits.z.max} mm` };
        }

        return { valid: true };
    }

    /**
     * Agregar comando al historial
     */
    addCommandToHistory(command, description, success = true) {
        const entry = {
            timestamp: new Date(),
            command: command,
            description: description,
            success: success
        };

        this.robotStatus.commandHistory.unshift(entry);
        
        // Mantener solo los últimos N comandos
        if (this.robotStatus.commandHistory.length > this.maxCommandHistory) {
            this.robotStatus.commandHistory = this.robotStatus.commandHistory.slice(0, this.maxCommandHistory);
        }

        this.robotStatus.lastCommand = entry;
        this.emit('commandExecuted', entry);
    }

    /**
     * Obtener historial de comandos
     */
    getCommandHistory() {
        return this.robotStatus.commandHistory;
    }

    /**
     * Obtener estado actual del robot
     */
    getStatus() {
        return { ...this.robotStatus };
    }

    /**
     * Iniciar actualizaciones periódicas del estado
     */
    startStatusUpdates() {
        if (this.statusUpdateInterval) {
            clearInterval(this.statusUpdateInterval);
        }

        this.statusUpdateInterval = setInterval(async () => {
            try {
                await this.updateStatus();
            } catch (error) {
                console.warn('Status update failed:', error);
            }
        }, 2000); // Actualizar cada 2 segundos
    }

    /**
     * Sistema de eventos
     */
    on(event, callback) {
        if (!this.eventListeners.has(event)) {
            this.eventListeners.set(event, []);
        }
        this.eventListeners.get(event).push(callback);
    }

    emit(event, data = null) {
        if (this.eventListeners.has(event)) {
            this.eventListeners.get(event).forEach(callback => {
                try {
                    callback(data);
                } catch (error) {
                    console.error(`Event listener error for ${event}:`, error);
                }
            });
        }
    }

    /**
     * Emitir cambios de estado específicos
     */
    emitStatusChanges(oldStatus, newStatus) {
        if (oldStatus.connected !== newStatus.connected) {
            this.emit('connectionChanged', newStatus.connected);
        }
        
        if (oldStatus.motorsEnabled !== newStatus.motorsEnabled) {
            this.emit('motorsChanged', newStatus.motorsEnabled);
        }
        
        if (JSON.stringify(oldStatus.position) !== JSON.stringify(newStatus.position)) {
            this.emit('positionChanged', newStatus.position);
        }
        
        if (oldStatus.effectorActive !== newStatus.effectorActive) {
            this.emit('effectorChanged', newStatus.effectorActive);
        }
    }
}

export default RobotController;