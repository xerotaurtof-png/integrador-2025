#!/usr/bin/env python3
import xmlrpc.client

def test_connection():
    server_url = "http://localhost:8080"
    print(f"Conectando a: {server_url}")
    
    try:
        # Crear conexión XML-RPC
        server = xmlrpc.client.ServerProxy(server_url)
        
        # Probar autenticación
        print("Probando autenticación...")
        result = server.authenticate("admin", "admin", "test-client")
        print(f"Resultado de autenticación: {result}")
        
        if result['success']:
            session_id = result['sessionToken']
            print(f"Session ID: {session_id}")
            
            # Probar obtener estado del robot
            print("Obteniendo estado del robot...")
            status_result = getattr(server, 'robot.getStatus')(session_id)
            print(f"Estado del robot: {status_result}")
            
            # Cerrar sesión  
            print("Cerrando sesión...")
            # Buscar método de logout - puede tener otro nombre
            methods = server.system.listMethods()
            logout_methods = [m for m in methods if 'logout' in m.lower() or 'disconnect' in m.lower()]
            print(f"Métodos de cierre: {logout_methods}")
            if logout_methods:
                logout_result = getattr(server, logout_methods[0])(session_id)
                print(f"Logout: {logout_result}")
            else:
                print("No se encontró método de logout")
        
    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    test_connection()