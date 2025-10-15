cmake_minimum_required(VERSION 3.10)
project(Robot3DF_Server VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Opciones de compilación
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# Directorios de include
include_directories(include)

# Buscar librerías requeridas
find_package(PkgConfig REQUIRED)

# Buscar xmlrpc-c (manualmente ya que pkg-config no funciona bien con esta biblioteca)
find_path(XMLRPC_INCLUDE_DIR xmlrpc-c/base.hpp
    PATHS /usr/include /usr/local/include
)

find_library(XMLRPC_CPP_LIB xmlrpc++
    PATHS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib
)

find_library(XMLRPC_SERVER_CPP_LIB xmlrpc_server++
    PATHS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib
)

find_library(XMLRPC_SERVER_ABYSS_CPP_LIB xmlrpc_server_abyss++
    PATHS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib
)

if(XMLRPC_INCLUDE_DIR AND XMLRPC_CPP_LIB AND XMLRPC_SERVER_CPP_LIB AND XMLRPC_SERVER_ABYSS_CPP_LIB)
    message(STATUS "Found XML-RPC C++ libraries")
    include_directories(${XMLRPC_INCLUDE_DIR})
    set(XMLRPC_LIBRARIES ${XMLRPC_CPP_LIB} ${XMLRPC_SERVER_CPP_LIB} ${XMLRPC_SERVER_ABYSS_CPP_LIB})
else()
    message(FATAL_ERROR "xmlrpc-c++ not found. Please install libxmlrpc-c++8-dev")
endif()

# Buscar SQLite3 para base de datos
find_package(SQLite3 REQUIRED)
if(SQLite3_FOUND)
    include_directories(${SQLite3_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "SQLite3 not found. Please install libsqlite3-dev")
endif()

# Buscar threads
find_package(Threads REQUIRED)

# Archivos fuente
set(SOURCES
    src/main.cpp
    src/xml_rpc_server.cpp
    src/robot_controller.cpp
    src/user_manager.cpp
    src/database_manager.cpp
    src/logger.cpp
)

# Archivos header
set(HEADERS
    include/xml_rpc_server.h
    include/robot_controller.h
    include/user_manager.h
    include/database_manager.h
    include/logger.h
    include/domain_objects.h
)

# Crear ejecutable
add_executable(robot3df_server ${SOURCES} ${HEADERS})

# Enlazar librerías
target_link_libraries(robot3df_server 
    ${XMLRPC_LIBRARIES}
    ${SQLite3_LIBRARIES}
    Threads::Threads
)

# Compilar flags
target_compile_options(robot3df_server PRIVATE ${XMLRPC_CFLAGS_OTHER})

# Crear directorio de logs si no existe
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/logs)

# Instalar ejecutable
install(TARGETS robot3df_server DESTINATION bin)

# Mensaje informativo
message(STATUS "Robot 3DF Server configuration completed")
message(STATUS "XMLRPC Libraries: ${XMLRPC_LIBRARIES}")
message(STATUS "SQLite3 Libraries: ${SQLite3_LIBRARIES}")