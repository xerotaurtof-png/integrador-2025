# Cliente Web Robot 3DF

Cliente web para el control remoto de un robot de 3 grados de libertad con configuración RRR y efector final tipo pinza.

## Descripción

Este cliente web permite controlar remotamente un robot 3DF a través de una interfaz web moderna y responsiva. Se comunica con el servidor del robot mediante XML-RPC y proporciona todas las funcionalidades necesarias para el control manual y automático del robot.

## Características

### 🔐 Autenticación y Seguridad
- Sistema de login con validación de credenciales
- Gestión de sesiones con renovación automática
- Diferentes niveles de privilegios (usuario/administrador)
- Persistencia de sesión en localStorage

### 🤖 Control del Robot
- **Control Manual:**
  - Conexión/desconexión del robot (solo administrador)
  - Habilitación/deshabilitación de motores
  - Movimiento a posiciones específicas (X, Y, Z)
  - Control de velocidad de movimiento
  - Activación/desactivación del efector final
  - Movimiento a posición de origen
  - Parada de emergencia

- **Modo Automático:**
  - Ejecución de archivos G-Code
  - Selección de archivos por usuario
  - Monitoreo de progreso de ejecución

### 📊 Monitoreo y Reportes
- Estado en tiempo real del robot
- Historial de comandos ejecutados
- Reportes de actividad por usuario
- Logs del sistema con filtros (solo administrador)
- Visualización de posición actual

### 📁 Gestión de Archivos
- Subida de archivos G-Code al servidor
- Lista de archivos disponibles por usuario
- Editor básico de G-Code
- Eliminación de archivos propios

### 👨‍💼 Panel de Administración
- Habilitación/deshabilitación de acceso remoto
- Reportes completos del sistema
- Gestión de usuarios y privilegios
- Acceso a logs completos del servidor

## Arquitectura

### Estructura del Proyecto
```
cliente-web/
├── index.html              # Página principal
├── assets/
│   ├── css/
│   │   └── style.css       # Estilos personalizados
│   └── js/
│       ├── app.js          # Aplicación principal
│       └── modules/
│           ├── xmlrpc-client.js    # Cliente XML-RPC
│           ├── auth-manager.js     # Gestión de autenticación
│           ├── robot-controller.js # Control del robot
│           └── ui-manager.js       # Gestión de interfaz
└── README.md               # Esta documentación
```

### Módulos Principales

#### 1. XMLRPCClient (`xmlrpc-client.js`)
Maneja la comunicación con el servidor XML-RPC:
- Construcción y parseo de mensajes XML-RPC
- Métodos específicos para el control del robot
- Manejo de errores de comunicación
- Serialización/deserialización de objetos de dominio

#### 2. AuthManager (`auth-manager.js`)
Gestiona la autenticación y sesiones:
- Login/logout de usuarios
- Validación de credenciales
- Persistencia de sesión
- Renovación automática de tokens
- Control de privilegios

#### 3. RobotController (`robot-controller.js`)
Controla la lógica del robot:
- Estado del robot en tiempo real
- Ejecución de comandos
- Validación de movimientos
- Historial de comandos
- Sistema de eventos

#### 4. UIManager (`ui-manager.js`)
Maneja la interfaz de usuario:
- Navegación entre tabs
- Actualización de elementos UI
- Notificaciones toast
- Formularios y controles
- Manejo de eventos de usuario

#### 5. Robot3DFApp (`app.js`)
Aplicación principal que coordina todos los módulos:
- Inicialización de la aplicación
- Coordinación entre módulos
- Manejo de eventos globales
- Recuperación de sesiones

## Tecnologías Utilizadas

- **Frontend:** HTML5, CSS3, JavaScript ES6+
- **Frameworks:** Bootstrap 5 para UI responsiva
- **Iconos:** Font Awesome 6
- **Comunicación:** XML-RPC sobre HTTP
- **Persistencia:** LocalStorage para sesiones

## Instalación y Configuración

### Requisitos
- Navegador web moderno con soporte ES6+
- Servidor web (Apache, Nginx, o servidor de desarrollo)
- Servidor XML-RPC del robot ejecutándose

### Despliegue

1. **Servidor web simple (desarrollo):**
   ```bash
   # En el directorio del cliente web
   python -m http.server 8000
   # o
   npx serve .
   ```

2. **Apache/Nginx:**
   - Copiar archivos al directorio web del servidor
   - Configurar CORS si el servidor del robot está en otro dominio

### Configuración

1. **URL del Servidor:**
   - Por defecto: `http://localhost:8080`
   - Modificable en el formulario de login

2. **CORS (si es necesario):**
   - El servidor XML-RPC debe permitir solicitudes desde el dominio web
   - Configurar headers apropiados en el servidor

## Uso

### Inicio de Sesión
1. Abrir `index.html` en el navegador
2. Ingresar credenciales de usuario
3. Especificar URL del servidor XML-RPC
4. Hacer clic en "Iniciar Sesión"

### Panel de Control
- **Estado del Robot:** Información en tiempo real
- **Control Manual:** Movimientos y control directo
- **Modo Automático:** Ejecución de archivos G-Code
- **Archivos G-Code:** Gestión de tareas
- **Reportes:** Historial y estadísticas
- **Administración:** Panel exclusivo para administradores

### Controles Principales
- **Conectar/Desconectar Robot:** Solo administradores
- **Habilitar/Deshabilitar Motores:** Todos los usuarios
- **Mover a Posición:** Especificar coordenadas X, Y, Z
- **Control de Efector:** Activar/desactivar pinza
- **Parada de Emergencia:** Detener inmediatamente

## API del Servidor

El cliente espera que el servidor XML-RPC implemente los siguientes métodos:

### Autenticación
- `authenticate(username, password)` - Validar credenciales
- Retorna: `{success, sessionToken, privileges}`

### Control del Robot
- `robot.connect(sessionToken)` - Conectar al robot
- `robot.disconnect(sessionToken)` - Desconectar del robot
- `robot.enableMotors(sessionToken)` - Habilitar motores
- `robot.disableMotors(sessionToken)` - Deshabilitar motores
- `robot.moveTo(sessionToken, x, y, z, velocity?)` - Mover a posición
- `robot.moveHome(sessionToken)` - Ir a origen
- `robot.activateEffector(sessionToken)` - Activar efector
- `robot.deactivateEffector(sessionToken)` - Desactivar efector
- `robot.getStatus(sessionToken)` - Obtener estado
- `robot.getPosition(sessionToken)` - Obtener posición
- `robot.setWorkMode(sessionToken, mode, coordinateSystem)` - Establecer modo

### Archivos
- `files.upload(sessionToken, filename, content)` - Subir archivo
- `files.list(sessionToken)` - Listar archivos
- `files.delete(sessionToken, filename)` - Eliminar archivo
- `robot.executeFile(sessionToken, filename)` - Ejecutar archivo

### Reportes
- `reports.getUserReport(sessionToken)` - Reporte del usuario
- `reports.getAdminReport(sessionToken, filters)` - Reporte admin
- `reports.getServerLog(sessionToken, filters)` - Log del servidor

### Administración
- `admin.enableRemoteAccess(sessionToken)` - Habilitar acceso remoto
- `admin.disableRemoteAccess(sessionToken)` - Deshabilitar acceso remoto
- `robot.listCommands(sessionToken)` - Listar comandos disponibles

## Seguridad

### Medidas Implementadas
- Validación de sesión en cada solicitud
- Timeout automático de sesión (2 horas)
- Renovación automática de tokens (cada 30 minutos)
- Control de privilegios por función
- Validación de límites de movimiento

### Recomendaciones
- Usar HTTPS en producción
- Configurar CORS restrictivo
- Implementar rate limiting en el servidor
- Usar credenciales seguras
- Monitorear logs de acceso

## Troubleshooting

### Problemas Comunes

1. **Error de conexión:**
   - Verificar que el servidor XML-RPC esté ejecutándose
   - Comprobar la URL del servidor
   - Revisar configuración de CORS

2. **Sesión expirada:**
   - La sesión tiene timeout automático
   - Volver a iniciar sesión

3. **Comandos no responden:**
   - Verificar conexión del robot
   - Comprobar que los motores estén habilitados
   - Revisar logs del servidor

4. **Archivos no cargan:**
   - Verificar permisos de usuario
   - Comprobar formato del archivo G-Code
   - Revisar tamaño del archivo

### Debug
En desarrollo (localhost), usar la consola del navegador:
```javascript
// Acceder al estado de la aplicación
window.debugRobot()

// Ver información específica
window.Robot3DFApp.getAppInfo()
```

## Desarrollo

### Agregar Nuevas Funcionalidades

1. **Nuevo módulo:**
   - Crear archivo en `assets/js/modules/`
   - Exportar clase como módulo ES6
   - Importar en `app.js`

2. **Nueva tab:**
   - Agregar elemento HTML en `index.html`
   - Implementar método `load[Tab]Tab()` en `UIManager`
   - Agregar caso en `switchTab()`

3. **Nuevo comando del robot:**
   - Agregar método en `XMLRPCClient`
   - Implementar lógica en `RobotController`
   - Crear UI en `UIManager`

### Estructura de Eventos
El sistema usa eventos personalizados para comunicación entre módulos:
- `userLogin` - Intento de login
- `userLogout` - Solicitud de logout
- Robot events - Estado, movimientos, errores

## Licencia

Este proyecto es parte del sistema integrador Robot 3DF y está destinado únicamente para uso académico y de desarrollo.

## Contacto

Para soporte técnico o reportar problemas, contactar al equipo de desarrollo del proyecto integrador Robot 3DF.