#!/usr/bin/env python3
import xmlrpc.client

def list_methods():
    server_url = "http://localhost:8080"
    print(f"Conectando a: {server_url}")
    
    try:
        # Crear conexión XML-RPC
        server = xmlrpc.client.ServerProxy(server_url)
        
        # Listar métodos disponibles
        print("Métodos disponibles:")
        methods = server.system.listMethods()
        for method in sorted(methods):
            print(f"  - {method}")
            
    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    list_methods()