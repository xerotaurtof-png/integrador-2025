# Robot 3DF - Proyecto Integrador 2025

Sistema completo de control robótico con arquitectura cliente-servidor, implementando comunicación XML-RPC entre un servidor C++ y cliente Python.

## 📋 Descripción del Proyecto

Este proyecto implementa un sistema distribuido para el control de un robot 3DF (3 Degrees of Freedom) con las siguientes características principales:

- **Servidor XML-RPC en C++**: Maneja la lógica de control del robot, autenticación de usuarios y persistencia de datos
- **Cliente Python**: Interfaz de línea de comandos para interactuar con el robot
- **Cliente Web**: Interfaz web moderna para control remoto del robot
- **Base de datos SQLite**: Almacenamiento de usuarios y logs del sistema
- **Sistema de logging**: Registro completo de actividades y comandos

## 🏗️ Arquitectura del Sistema

```
┌─────────────────┐    ┌──────────────────┐    ┌─────────────────┐
│   Cliente Web   │    │  Cliente Python  │    │ Otros Clientes  │
│   (HTML/JS)     │    │    (CLI)         │    │                 │
└─────────┬───────┘    └─────────┬────────┘    └─────────┬───────┘
          │                      │                        │
          └──────────────────────┼────────────────────────┘
                                 │
                         XML-RPC over HTTP
                                 │
                    ┌────────────┴────────────┐
                    │   Servidor C++          │
                    │  ┌─────────────────────┐│
                    │  │  XML-RPC Server     ││
                    │  │  ┌─────────────────┐││
                    │  │  │ Robot Controller│││
                    │  │  │ User Manager    │││
                    │  │  │ Database Mgr    │││
                    │  │  │ Logger          │││
                    │  │  └─────────────────┘││
                    │  └─────────────────────┘│
                    └─────────────────────────┘
                                 │
                    ┌────────────┴────────────┐
                    │      SQLite DB          │
                    │   ┌─────────────────┐   │
                    │   │ Users           │   │
                    │   │ Sessions        │   │
                    │   │ Logs            │   │
                    │   └─────────────────┘   │
                    └─────────────────────────┘
```

## 🚀 Características Principales

### Servidor C++ (XML-RPC)
- **Control del Robot**: Movimiento, posicionamiento, control de motores y efectores
- **Gestión de Usuarios**: Autenticación, sesiones, permisos granulares
- **Base de Datos**: SQLite para persistencia de usuarios y logs
- **Logging Avanzado**: Registro en CSV con timestamps, usuarios y detalles de comandos
- **Simulación de Hardware**: Sistema completo de simulación para desarrollo y pruebas

### Cliente Python (CLI)
- **Interfaz Interactiva**: CLI completa con comandos intuitivos
- **Autenticación**: Login/logout con gestión de sesiones
- **Control Completo**: Acceso a todas las funcionalidades del robot
- **Modo Batch**: Ejecución de comandos individuales desde línea de comandos

### Cliente Web
- **Interfaz Moderna**: HTML5 + CSS3 + JavaScript modular
- **Responsive Design**: Compatible con desktop y dispositivos móviles  
- **Control Visual**: Paneles interactivos para todas las funciones
- **Real-time**: Comunicación asíncrona con el servidor

## 📦 Estructura del Proyecto

```
integrador-2025/
├── servidor-cpp/           # Servidor XML-RPC en C++
│   ├── CMakeLists.txt     # Configuración de compilación
│   ├── include/           # Headers (.h)
│   │   ├── domain_objects.h
│   │   ├── xml_rpc_server.h
│   │   ├── robot_controller.h
│   │   ├── user_manager.h
│   │   ├── database_manager.h
│   │   └── logger.h
│   ├── src/               # Código fuente (.cpp)
│   │   ├── main.cpp
│   │   ├── xml_rpc_server.cpp
│   │   ├── robot_controller.cpp
│   │   ├── user_manager.cpp
│   │   ├── database_manager.cpp
│   │   └── logger.cpp
│   ├── build/             # Archivos de compilación
│   ├── logs/              # Logs del sistema
│   └── robot3df.db       # Base de datos SQLite
├── cliente-python/         # Cliente Python CLI
│   ├── robot_client.py    # Cliente principal
│   ├── test_connection.py # Test de conexión
│   └── list_methods.py    # Utilidad de introspección
├── cliente-web/           # Cliente web
│   ├── index.html         # Página principal
│   ├── style.css          # Estilos
│   ├── js/               # Módulos JavaScript
│   │   ├── app.js
│   │   ├── xmlrpc-client.js
│   │   ├── auth-manager.js
│   │   ├── robot-controller.js
│   │   └── ui-manager.js
│   └── assets/           # Recursos estáticos
└── README.md             # Este archivo
```

## 🛠️ Instalación y Configuración

### Prerrequisitos

#### Para el Servidor C++:
```bash
# Ubuntu/Debian
sudo apt update
sudo apt install cmake pkg-config libxmlrpc-c++8-dev libsqlite3-dev

# Compiladores
sudo apt install build-essential g++
```

#### Para el Cliente Python:
```bash
# Python 3.6+ (generalmente ya instalado)
python3 --version
```

#### Para el Cliente Web:
- Cualquier servidor HTTP (Apache, Nginx, Python HTTP server, etc.)

### Compilación del Servidor

```bash
cd servidor-cpp/
mkdir build
cd build/
cmake ..
make

# El ejecutable se genera en build/robot3df_server
```

### Configuración Inicial

1. **Compilar el servidor**:
```bash
cd servidor-cpp/build
cmake .. && make
```

2. **Iniciar el servidor**:
```bash
./robot3df_server
# O especificar puerto personalizado:
./robot3df_server -p 8081
```

3. **Probar cliente Python**:
```bash
cd cliente-python/
python3 robot_client.py
```

4. **Configurar cliente web**:
```bash
cd cliente-web/
python3 -m http.server 8000
# Abrir http://localhost:8000 en el navegador
```

## 🚀 Uso del Sistema

### Servidor XML-RPC

```bash
# Iniciar servidor en puerto por defecto (8080)
./robot3df_server

# Iniciar en puerto personalizado
./robot3df_server -p 9090

# Especificar directorio de logs
./robot3df_server -l /var/log/robot3df

# Ver ayuda completa
./robot3df_server --help
```

### Cliente Python

```bash
# Modo interactivo
python3 robot_client.py

# Conectar a servidor remoto
python3 robot_client.py -s http://192.168.1.100:8080

# Autenticación automática y obtener estado
python3 robot_client.py -u admin -p admin --status

# Ver ayuda
python3 robot_client.py --help
```

#### Comandos CLI del Cliente Python:
```
robot3df> help                          # Mostrar ayuda
robot3df> login admin admin             # Autenticarse
robot3df [admin]> status                # Ver estado del robot
robot3df [admin]> move 10 20 30 75      # Mover a posición (x,y,z) velocidad
robot3df [admin]> home                  # Mover a posición home
robot3df [admin]> motor 1 50            # Controlar motor específico
robot3df [admin]> effector open         # Controlar efector
robot3df [admin]> stop                  # Parada de emergencia
robot3df [admin]> logout                # Cerrar sesión
robot3df> quit                          # Salir
```

### Cliente Web

1. Abrir `cliente-web/index.html` en un navegador
2. Configurar la URL del servidor XML-RPC
3. Autenticarse con credenciales válidas
4. Usar los paneles de control para interactuar con el robot

## 👥 Usuarios Predeterminados

El sistema viene configurado con usuarios de prueba:

| Usuario   | Contraseña | Permisos     | Descripción |
|-----------|------------|--------------|-------------|
| `admin`   | `admin`    | Administrador| Control completo del sistema |
| `user1`   | `user1`    | Usuario      | Control básico del robot |
| `operator`| `operator` | Usuario      | Operación estándar |

## 📡 API XML-RPC

### Métodos de Autenticación
- `authenticate(username, password, client_info)` → `{success, sessionToken, privileges, message}`

### Métodos del Robot
- `robot.getStatus(sessionToken)` → `{success, data, message}`
- `robot.moveTo(sessionToken, x, y, z, speed)` → `{success, message}`
- `robot.connect(sessionToken)` → `{success, message}`
- `robot.enableMotors(sessionToken)` → `{success, message}`

### Ejemplo de Respuesta:
```json
{
  "success": true,
  "data": {
    "connected": true,
    "motorsEnabled": true,
    "isMoving": false,
    "position": {"x": 10.5, "y": 20.0, "z": 15.2},
    "workMode": "manual",
    "coordinateSystem": "absolute",
    "effectorActive": false
  },
  "message": "Estado obtenido correctamente"
}
```

## 📊 Sistema de Logging

Los logs se almacenan en formato CSV en el directorio `logs/`:

```csv
Date,Time,Level,Module,Message,UserID,ClientIP
2025-10-15,11:02:36,INFO,SERVER,Servidor XML-RPC iniciado en puerto 8080,,
2025-10-15,11:02:45,INFO,USER,User authenticated: admin,admin,python-client
2025-10-15,11:02:50,INFO,ROBOT,Robot Command: MOVE - SUCCESS - Movimiento completado,admin,
```

Niveles de log: `DEBUG`, `INFO`, `WARNING`, `ERROR`, `CRITICAL`, `REQUEST`

## 🔧 Configuración Avanzada

### Variables de Entorno del Servidor:
- `ROBOT3DF_PORT`: Puerto del servidor (default: 8080)
- `ROBOT3DF_DB_PATH`: Ruta de la base de datos (default: robot3df.db)
- `ROBOT3DF_LOG_DIR`: Directorio de logs (default: logs/)

### Configuración de Base de Datos:
La base de datos SQLite se crea automáticamente con las siguientes tablas:
- `users`: Información de usuarios y credenciales
- `sessions`: Sesiones activas
- `logs`: Registro de actividades del sistema

## 🧪 Testing

### Test de Conexión:
```bash
cd cliente-python/
python3 test_connection.py
```

### Introspección XML-RPC:
```bash
python3 list_methods.py
```

### Test del Cliente Web:
1. Abrir `cliente-web/index.html`
2. Verificar conexión con el servidor
3. Probar autenticación y comandos básicos

## 🐛 Troubleshooting

### Problema: "Connection refused"
- **Causa**: Servidor no está ejecutándose
- **Solución**: Verificar que `robot3df_server` esté corriendo en el puerto correcto

### Problema: "Method not defined"
- **Causa**: Versión incompatible del cliente/servidor
- **Solución**: Verificar métodos disponibles con `list_methods.py`

### Problema: "Invalid session"
- **Causa**: Sesión expirada o inválida
- **Solución**: Autenticarse nuevamente

### Problema: Compilación falla
- **Causa**: Dependencias faltantes
- **Solución**: Instalar libxmlrpc-c++8-dev y libsqlite3-dev

## 📈 Desarrollo y Extensión

### Agregar Nuevos Métodos XML-RPC:
1. Definir en `xml_rpc_server.h`
2. Implementar en `xml_rpc_server.cpp`
3. Registrar en `setupMethods()`
4. Actualizar cliente Python/Web

### Agregar Nuevos Tipos de Usuario:
1. Modificar enum en `domain_objects.h`
2. Actualizar `user_manager.cpp`
3. Ajustar permisos en métodos XML-RPC

### Personalizar Logging:
1. Modificar `logger.h` para nuevos niveles
2. Implementar formatos personalizados en `logger.cpp`
3. Agregar filtros y rotación de logs

## 🤝 Contribuciones

Para contribuir al proyecto:
1. Fork el repositorio
2. Crear branch para feature (`git checkout -b feature/nueva-funcionalidad`)
3. Commit cambios (`git commit -am 'Agregar nueva funcionalidad'`)
4. Push al branch (`git push origin feature/nueva-funcionalidad`)
5. Crear Pull Request

## 📄 Licencia

Este proyecto es parte del curso "Proyecto Integrador 2025" y está destinado para fines educativos.

## 📞 Soporte

Para problemas o preguntas:
- Verificar sección de Troubleshooting
- Revisar logs del servidor en `logs/`
- Usar herramientas de debugging incluidas

---

**Robot 3DF Control System** - Proyecto Integrador 2025  
*Arquitectura Cliente-Servidor con XML-RPC*