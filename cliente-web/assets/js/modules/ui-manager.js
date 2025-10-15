/**
 * Gestor de la interfaz de usuario
 * Maneja la navegación, actualización de UI y notificaciones
 */

class UIManager {
    constructor() {
        this.currentTab = 'status';
        this.isLoggedIn = false;
        this.currentUser = null;
        this.notifications = [];
        this.robotController = null;
        
        this.initializeEventListeners();
    }

    /**
     * Inicializa los event listeners de la UI
     */
    initializeEventListeners() {
        // Tab navigation
        document.addEventListener('click', (e) => {
            if (e.target.hasAttribute('data-tab')) {
                this.switchTab(e.target.getAttribute('data-tab'));
            }
        });

        // Login form
        const loginForm = document.getElementById('login-form');
        if (loginForm) {
            loginForm.addEventListener('submit', this.handleLogin.bind(this));
        }

        // Logout button
        const logoutBtn = document.getElementById('logout-btn');
        if (logoutBtn) {
            logoutBtn.addEventListener('click', this.handleLogout.bind(this));
        }
    }

    /**
     * Muestra la pantalla de login
     */
    showLogin() {
        document.getElementById('login-container').classList.remove('d-none');
        document.getElementById('main-container').classList.add('d-none');
        this.isLoggedIn = false;
        this.currentUser = null;
        
        // Limpiar formulario
        const form = document.getElementById('login-form');
        if (form) {
            form.reset();
        }
        
        this.clearNotifications();
    }

    /**
     * Muestra la aplicación principal
     */
    showMainApp(user) {
        document.getElementById('login-container').classList.add('d-none');
        document.getElementById('main-container').classList.remove('d-none');
        this.isLoggedIn = true;
        this.currentUser = user;
        
        // Actualizar información de usuario en navbar
        const userInfo = document.getElementById('user-info');
        if (userInfo) {
            const userText = `${user.username} (${user.isAdmin ? 'Administrador' : 'Usuario'})`;
            userInfo.textContent = userText;
        }

        // Mostrar/ocultar elementos según privilegios
        this.updateUIForUserPrivileges(user);
        
        // Cargar tab por defecto
        this.switchTab('status');
        
        this.showNotification('Sesión iniciada exitosamente', 'success');
    }

    /**
     * Actualiza la UI según los privilegios del usuario
     */
    updateUIForUserPrivileges(user) {
        const adminElements = document.querySelectorAll('.admin-only');
        
        adminElements.forEach(element => {
            if (user.isAdmin) {
                element.classList.remove('d-none');
            } else {
                element.classList.add('d-none');
            }
        });
    }

    /**
     * Cambia entre tabs de la aplicación
     */
    switchTab(tabName) {
        // Remover clase active de tabs actuales
        document.querySelectorAll('.tab-content').forEach(tab => {
            tab.classList.remove('active');
        });
        
        document.querySelectorAll('[data-tab]').forEach(btn => {
            btn.classList.remove('active');
        });

        // Activar nuevo tab
        const tabElement = document.getElementById(`tab-${tabName}`);
        const tabButton = document.querySelector(`[data-tab="${tabName}"]`);
        
        if (tabElement && tabButton) {
            tabElement.classList.add('active');
            tabButton.classList.add('active');
            this.currentTab = tabName;
            
            // Cargar contenido del tab si es necesario
            this.loadTabContent(tabName);
        }
    }

    /**
     * Carga el contenido específico de cada tab
     */
    async loadTabContent(tabName) {
        switch (tabName) {
            case 'status':
                await this.loadStatusTab();
                break;
            case 'manual':
                await this.loadManualTab();
                break;
            case 'automatic':
                await this.loadAutomaticTab();
                break;
            case 'files':
                await this.loadFilesTab();
                break;
            case 'reports':
                await this.loadReportsTab();
                break;
            case 'admin':
                if (this.currentUser && this.currentUser.isAdmin) {
                    await this.loadAdminTab();
                }
                break;
        }
    }

    /**
     * Carga el contenido del tab de estado
     */
    async loadStatusTab() {
        if (!this.robotController) return;

        try {
            const status = this.robotController.getStatus();
            const history = this.robotController.getCommandHistory();
            
            // Actualizar información general
            this.updateGeneralInfo(status);
            
            // Actualizar historial de comandos
            this.updateCommandHistory(history);
            
        } catch (error) {
            console.error('Error loading status tab:', error);
            this.showNotification('Error al cargar el estado del robot', 'error');
        }
    }

    /**
     * Actualiza la información general del robot
     */
    updateGeneralInfo(status) {
        const generalInfo = document.getElementById('general-info');
        if (!generalInfo) return;

        const connectionBadge = status.connected ? 
            '<span class="badge bg-success">Conectado</span>' : 
            '<span class="badge bg-danger">Desconectado</span>';
            
        const motorsBadge = status.motorsEnabled ? 
            '<span class="badge bg-success">Habilitados</span>' : 
            '<span class="badge bg-secondary">Deshabilitados</span>';
            
        const effectorBadge = status.effectorActive ? 
            '<span class="badge bg-warning">Activo</span>' : 
            '<span class="badge bg-secondary">Inactivo</span>';

        generalInfo.innerHTML = `
            <div class="mb-3">
                <strong>Conexión del Robot:</strong> ${connectionBadge}
            </div>
            <div class="mb-3">
                <strong>Estado de Motores:</strong> ${motorsBadge}
            </div>
            <div class="mb-3">
                <strong>Posición Actual:</strong>
                <ul class="list-unstyled ms-3 mt-2">
                    <li><strong>X:</strong> ${status.position.x.toFixed(2)} mm</li>
                    <li><strong>Y:</strong> ${status.position.y.toFixed(2)} mm</li>
                    <li><strong>Z:</strong> ${status.position.z.toFixed(2)} mm</li>
                </ul>
            </div>
            <div class="mb-3">
                <strong>Efector Final:</strong> ${effectorBadge}
            </div>
            <div class="mb-3">
                <strong>Modo de Trabajo:</strong> ${status.workMode} (${status.coordinateSystem})
            </div>
            <div class="mb-3">
                <strong>Estado:</strong> ${status.isMoving ? 
                    '<span class="badge bg-info">En movimiento</span>' : 
                    '<span class="badge bg-success">Listo</span>'}
            </div>
        `;
    }

    /**
     * Actualiza el historial de comandos
     */
    updateCommandHistory(history) {
        const historyContainer = document.getElementById('command-history');
        if (!historyContainer) return;

        if (history.length === 0) {
            historyContainer.innerHTML = '<p class="text-muted">No hay comandos en el historial</p>';
            return;
        }

        const historyHTML = history.slice(0, 10).map(entry => {
            const timeString = entry.timestamp.toLocaleTimeString();
            const statusIcon = entry.success ? 
                '<i class="fas fa-check text-success"></i>' : 
                '<i class="fas fa-times text-danger"></i>';
                
            return `
                <div class="d-flex align-items-center mb-2 p-2 border-bottom">
                    <div class="me-2">${statusIcon}</div>
                    <div class="flex-grow-1">
                        <div class="fw-bold">${entry.command}</div>
                        <small class="text-muted">${entry.description}</small>
                    </div>
                    <small class="text-muted">${timeString}</small>
                </div>
            `;
        }).join('');

        historyContainer.innerHTML = historyHTML;
    }

    /**
     * Carga el contenido del tab de control manual
     */
    async loadManualTab() {
        const tabContent = document.getElementById('tab-manual').querySelector('.card-body');
        
        tabContent.innerHTML = `
            <div class="row">
                <div class="col-md-6">
                    <h6><i class="fas fa-cog"></i> Control de Conexión</h6>
                    <div class="mb-3">
                        <button class="btn btn-success control-btn" id="connect-robot">
                            <i class="fas fa-plug"></i> Conectar Robot
                        </button>
                        <button class="btn btn-warning control-btn" id="disconnect-robot">
                            <i class="fas fa-unlink"></i> Desconectar Robot
                        </button>
                    </div>
                    
                    <h6><i class="fas fa-power-off"></i> Control de Motores</h6>
                    <div class="mb-3">
                        <button class="btn btn-primary control-btn" id="enable-motors">
                            <i class="fas fa-play"></i> Habilitar Motores
                        </button>
                        <button class="btn btn-secondary control-btn" id="disable-motors">
                            <i class="fas fa-stop"></i> Deshabilitar Motores
                        </button>
                    </div>

                    <h6><i class="fas fa-hand-grab"></i> Control de Efector</h6>
                    <div class="mb-3">
                        <button class="btn btn-info control-btn" id="activate-effector">
                            <i class="fas fa-hand-grab"></i> Activar Efector
                        </button>
                        <button class="btn btn-outline-info control-btn" id="deactivate-effector">
                            <i class="fas fa-hand"></i> Desactivar Efector
                        </button>
                    </div>
                </div>
                
                <div class="col-md-6">
                    <h6><i class="fas fa-arrows-alt"></i> Control de Posición</h6>
                    <div class="position-display">
                        <div class="row">
                            <div class="col-md-4 coordinate-input">
                                <label for="pos-x-input" class="form-label">X (mm)</label>
                                <input type="number" class="form-control" id="pos-x-input" 
                                       min="-500" max="500" step="0.1" value="0">
                            </div>
                            <div class="col-md-4 coordinate-input">
                                <label for="pos-y-input" class="form-label">Y (mm)</label>
                                <input type="number" class="form-control" id="pos-y-input" 
                                       min="-500" max="500" step="0.1" value="0">
                            </div>
                            <div class="col-md-4 coordinate-input">
                                <label for="pos-z-input" class="form-label">Z (mm)</label>
                                <input type="number" class="form-control" id="pos-z-input" 
                                       min="0" max="400" step="0.1" value="0">
                            </div>
                        </div>
                        
                        <div class="row mt-2">
                            <div class="col-md-6">
                                <label for="velocity-input" class="form-label">Velocidad (mm/s)</label>
                                <input type="number" class="form-control" id="velocity-input" 
                                       min="1" max="100" step="1" value="10">
                            </div>
                            <div class="col-md-6 d-flex align-items-end">
                                <button class="btn btn-primary w-100" id="move-to-position">
                                    <i class="fas fa-arrow-right"></i> Mover a Posición
                                </button>
                            </div>
                        </div>
                        
                        <div class="row mt-3">
                            <div class="col-md-6">
                                <button class="btn btn-success w-100" id="move-home">
                                    <i class="fas fa-home"></i> Ir a Origen
                                </button>
                            </div>
                            <div class="col-md-6">
                                <button class="btn btn-danger emergency-stop w-100" id="emergency-stop">
                                    <i class="fas fa-exclamation-triangle"></i> PARADA DE EMERGENCIA
                                </button>
                            </div>
                        </div>
                    </div>

                    <h6 class="mt-4"><i class="fas fa-cogs"></i> Modo de Trabajo</h6>
                    <div class="row">
                        <div class="col-md-6">
                            <select class="form-select" id="work-mode">
                                <option value="manual">Manual</option>
                                <option value="automatic">Automático</option>
                            </select>
                        </div>
                        <div class="col-md-6">
                            <select class="form-select" id="coordinate-system">
                                <option value="absolute">Absoluto</option>
                                <option value="relative">Relativo</option>
                            </select>
                        </div>
                    </div>
                </div>
            </div>
        `;

        this.attachManualControlEvents();
    }

    /**
     * Adjunta eventos para controles manuales
     */
    attachManualControlEvents() {
        if (!this.robotController) return;

        // Control de conexión
        document.getElementById('connect-robot')?.addEventListener('click', async () => {
            if (this.currentUser && this.currentUser.isAdmin) {
                await this.executeCommand(() => this.robotController.connectRobot());
            } else {
                this.showNotification('Solo el administrador puede conectar/desconectar el robot', 'warning');
            }
        });

        document.getElementById('disconnect-robot')?.addEventListener('click', async () => {
            if (this.currentUser && this.currentUser.isAdmin) {
                await this.executeCommand(() => this.robotController.disconnectRobot());
            } else {
                this.showNotification('Solo el administrador puede conectar/desconectar el robot', 'warning');
            }
        });

        // Control de motores
        document.getElementById('enable-motors')?.addEventListener('click', async () => {
            await this.executeCommand(() => this.robotController.enableMotors());
        });

        document.getElementById('disable-motors')?.addEventListener('click', async () => {
            await this.executeCommand(() => this.robotController.disableMotors());
        });

        // Control de efector
        document.getElementById('activate-effector')?.addEventListener('click', async () => {
            await this.executeCommand(() => this.robotController.activateEffector());
        });

        document.getElementById('deactivate-effector')?.addEventListener('click', async () => {
            await this.executeCommand(() => this.robotController.deactivateEffector());
        });

        // Movimiento
        document.getElementById('move-to-position')?.addEventListener('click', async () => {
            const x = parseFloat(document.getElementById('pos-x-input').value);
            const y = parseFloat(document.getElementById('pos-y-input').value);
            const z = parseFloat(document.getElementById('pos-z-input').value);
            const velocity = parseFloat(document.getElementById('velocity-input').value);
            
            await this.executeCommand(() => this.robotController.moveToPosition(x, y, z, velocity));
        });

        document.getElementById('move-home')?.addEventListener('click', async () => {
            await this.executeCommand(() => this.robotController.moveToHome());
        });

        // Modo de trabajo
        document.getElementById('work-mode')?.addEventListener('change', async (e) => {
            const mode = e.target.value;
            const coordSystem = document.getElementById('coordinate-system').value;
            await this.executeCommand(() => this.robotController.setWorkMode(mode, coordSystem));
        });

        document.getElementById('coordinate-system')?.addEventListener('change', async (e) => {
            const coordSystem = e.target.value;
            const mode = document.getElementById('work-mode').value;
            await this.executeCommand(() => this.robotController.setWorkMode(mode, coordSystem));
        });
    }

    /**
     * Ejecuta un comando del robot con manejo de errores
     */
    async executeCommand(commandFunction) {
        try {
            const result = await commandFunction();
            this.showNotification(result.message, 'success');
            
            // Actualizar status widget
            this.updateRobotStatusWidget();
            
        } catch (error) {
            console.error('Command execution failed:', error);
            this.showNotification(error.message, 'error');
        }
    }

    /**
     * Actualiza el widget de estado del robot en la barra lateral
     */
    updateRobotStatusWidget() {
        if (!this.robotController) return;

        const status = this.robotController.getStatus();
        
        // Actualizar estado de conexión
        const connectionStatus = document.getElementById('connection-status');
        if (connectionStatus) {
            if (status.connected) {
                connectionStatus.textContent = 'Conectado';
                connectionStatus.className = 'badge bg-success';
            } else {
                connectionStatus.textContent = 'Desconectado';
                connectionStatus.className = 'badge bg-danger';
            }
        }

        // Actualizar posición
        document.getElementById('pos-x').textContent = status.position.x.toFixed(2);
        document.getElementById('pos-y').textContent = status.position.y.toFixed(2);
        document.getElementById('pos-z').textContent = status.position.z.toFixed(2);

        // Actualizar estado del efector
        const effectorStatus = document.getElementById('effector-status');
        if (effectorStatus) {
            if (status.effectorActive) {
                effectorStatus.textContent = 'Activado';
                effectorStatus.className = 'badge bg-warning';
            } else {
                effectorStatus.textContent = 'Desactivado';
                effectorStatus.className = 'badge bg-secondary';
            }
        }
    }

    /**
     * Maneja el proceso de login
     */
    async handleLogin(event) {
        event.preventDefault();
        
        const username = document.getElementById('username').value;
        const password = document.getElementById('password').value;
        const serverUrl = document.getElementById('server-url').value;
        
        // Mostrar loading
        this.showLoginLoading(true);
        
        try {
            // Emitir evento de login para que AuthManager lo maneje
            const loginEvent = new CustomEvent('userLogin', {
                detail: { username, password, serverUrl }
            });
            document.dispatchEvent(loginEvent);
            
        } catch (error) {
            this.showLoginError(error.message);
            this.showLoginLoading(false);
        }
    }

    /**
     * Maneja el logout
     */
    handleLogout() {
        const logoutEvent = new CustomEvent('userLogout');
        document.dispatchEvent(logoutEvent);
    }

    /**
     * Muestra/oculta el loading del login
     */
    showLoginLoading(show) {
        const submitBtn = document.querySelector('#login-form button[type="submit"]');
        if (show) {
            submitBtn.innerHTML = '<span class="loading-spinner"></span> Conectando...';
            submitBtn.disabled = true;
        } else {
            submitBtn.innerHTML = '<i class="fas fa-sign-in-alt"></i> Iniciar Sesión';
            submitBtn.disabled = false;
        }
    }

    /**
     * Muestra error de login
     */
    showLoginError(message) {
        const errorDiv = document.getElementById('login-error');
        errorDiv.textContent = message;
        errorDiv.classList.remove('d-none');
        
        // Ocultar después de 5 segundos
        setTimeout(() => {
            errorDiv.classList.add('d-none');
        }, 5000);
    }

    /**
     * Muestra notificaciones toast
     */
    showNotification(message, type = 'info') {
        const notification = {
            id: Date.now(),
            message: message,
            type: type,
            timestamp: new Date()
        };

        this.notifications.push(notification);
        this.renderNotification(notification);

        // Auto-remove después de 5 segundos
        setTimeout(() => {
            this.removeNotification(notification.id);
        }, 5000);
    }

    /**
     * Renderiza una notificación
     */
    renderNotification(notification) {
        const container = this.getNotificationContainer();
        
        const toastElement = document.createElement('div');
        toastElement.className = `alert alert-${this.getBootstrapAlertClass(notification.type)} alert-dismissible fade show toast-custom`;
        toastElement.setAttribute('data-notification-id', notification.id);
        
        toastElement.innerHTML = `
            ${notification.message}
            <button type="button" class="btn-close" data-bs-dismiss="alert"></button>
        `;

        container.appendChild(toastElement);

        // Animar entrada
        setTimeout(() => {
            toastElement.classList.add('fade-in');
        }, 10);
    }

    /**
     * Obtiene el contenedor de notificaciones
     */
    getNotificationContainer() {
        let container = document.getElementById('notification-container');
        if (!container) {
            container = document.createElement('div');
            container.id = 'notification-container';
            container.style.cssText = `
                position: fixed;
                top: 20px;
                right: 20px;
                z-index: 9999;
                min-width: 300px;
            `;
            document.body.appendChild(container);
        }
        return container;
    }

    /**
     * Convierte tipos de notificación a clases de Bootstrap
     */
    getBootstrapAlertClass(type) {
        const classMap = {
            'success': 'success',
            'error': 'danger',
            'warning': 'warning',
            'info': 'info'
        };
        return classMap[type] || 'info';
    }

    /**
     * Remueve una notificación
     */
    removeNotification(notificationId) {
        const element = document.querySelector(`[data-notification-id="${notificationId}"]`);
        if (element) {
            element.remove();
        }
        
        this.notifications = this.notifications.filter(n => n.id !== notificationId);
    }

    /**
     * Limpia todas las notificaciones
     */
    clearNotifications() {
        this.notifications = [];
        const container = document.getElementById('notification-container');
        if (container) {
            container.innerHTML = '';
        }
    }

    /**
     * Establece el controlador del robot
     */
    setRobotController(controller) {
        this.robotController = controller;
        
        // Configurar listeners para eventos del robot
        if (controller) {
            controller.on('connectionChanged', (connected) => {
                this.updateRobotStatusWidget();
            });
            
            controller.on('positionChanged', (position) => {
                this.updateRobotStatusWidget();
            });
            
            controller.on('commandExecuted', (command) => {
                if (this.currentTab === 'status') {
                    this.loadStatusTab();
                }
            });
        }
    }

    /**
     * Métodos stub para tabs que se implementarán después
     */
    async loadAutomaticTab() {
        // TODO: Implementar tab automático
    }

    async loadFilesTab() {
        // TODO: Implementar tab de archivos
    }

    async loadReportsTab() {
        // TODO: Implementar tab de reportes
    }

    async loadAdminTab() {
        // TODO: Implementar tab de administración
    }
}

export default UIManager;