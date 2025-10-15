#!/usr/bin/env python3
"""
Cliente Python XML-RPC para Robot 3DF
Proyecto Integrador 2025

Este cliente se conecta al servidor C++ XML-RPC del Robot 3DF y proporciona
una interfaz de línea de comandos para interactuar con el robot.

Funcionalidades:
- Autenticación de usuarios
- Control de movimiento del robot
- Estado del robot
- Control de efectores
- Interfaz CLI interactiva
"""

import xmlrpc.client
import sys
import argparse
import getpass
from typing import Optional, Dict, Any
import json
from datetime import datetime

class RobotClient:
    """Cliente XML-RPC para el Robot 3DF"""
    
    def __init__(self, server_url: str):
        """
        Inicializar cliente XML-RPC
        
        Args:
            server_url: URL del servidor XML-RPC (ej: http://localhost:8080)
        """
        self.server_url = server_url
        self.server = xmlrpc.client.ServerProxy(server_url, verbose=False)
        self.session_token = None
        self.username = None
        
    def authenticate(self, username: str, password: str) -> bool:
        """
        Autenticar usuario con el servidor
        
        Args:
            username: Nombre de usuario
            password: Contraseña
            
        Returns:
            bool: True si la autenticación fue exitosa
        """
        try:
            result = self.server.authenticate(username, password, "python-client")
            
            if result['success']:
                self.session_token = result['sessionToken']
                self.username = username
                print(f"✓ Autenticación exitosa para usuario: {username}")
                print(f"  Permisos: {result['privileges']}")
                return True
            else:
                print(f"✗ Error de autenticación: {result['message']}")
                return False
                
        except Exception as e:
            print(f"✗ Error conectando al servidor: {e}")
            return False
    
    def logout(self) -> bool:
        """
        Cerrar sesión en el servidor
        
        Returns:
            bool: True si el logout fue exitoso
        """
        if not self.session_token:
            print("✗ No hay sesión activa")
            return False
            
        try:
            result = self.server.logout(self.session_token)
            if result['success']:
                print("✓ Sesión cerrada correctamente")
                self.session_token = None
                self.username = None
                return True
            else:
                print(f"✗ Error cerrando sesión: {result['message']}")
                return False
        except Exception as e:
            print(f"✗ Error al cerrar sesión: {e}")
            return False
    
    def get_robot_status(self) -> Optional[Dict[str, Any]]:
        """
        Obtener el estado actual del robot
        
        Returns:
            Dict con el estado del robot o None si hay error
        """
        if not self._check_session():
            return None
            
        try:
            result = getattr(self.server, 'robot.getStatus')(self.session_token)
            if result['success']:
                return result['data']
            else:
                print(f"✗ Error obteniendo estado: {result['message']}")
                return None
        except Exception as e:
            print(f"✗ Error obteniendo estado del robot: {e}")
            return None
    
    def move_robot(self, x: float, y: float, z: float, speed: float = 50.0) -> bool:
        """
        Mover el robot a una posición específica
        
        Args:
            x, y, z: Coordenadas de destino
            speed: Velocidad de movimiento (0-100)
            
        Returns:
            bool: True si el comando fue exitoso
        """
        if not self._check_session():
            return False
            
        try:
            result = getattr(self.server, 'robot.moveTo')(self.session_token, x, y, z, speed)
            if result['success']:
                print(f"✓ Robot moviéndose a posición ({x}, {y}, {z}) a velocidad {speed}%")
                return True
            else:
                print(f"✗ Error moviendo robot: {result['message']}")
                return False
        except Exception as e:
            print(f"✗ Error en comando de movimiento: {e}")
            return False
    
    def home_robot(self) -> bool:
        """
        Mover el robot a la posición home
        
        Returns:
            bool: True si el comando fue exitoso
        """
        if not self._check_session():
            return False
            
        try:
            result = self.server.homeRobot(self.session_token)
            if result['success']:
                print("✓ Robot moviéndose a posición home")
                return True
            else:
                print(f"✗ Error moviendo robot home: {result['message']}")
                return False
        except Exception as e:
            print(f"✗ Error en comando home: {e}")
            return False
    
    def emergency_stop(self) -> bool:
        """
        Activar parada de emergencia
        
        Returns:
            bool: True si el comando fue exitoso
        """
        if not self._check_session():
            return False
            
        try:
            result = self.server.emergencyStop(self.session_token)
            if result['success']:
                print("🛑 PARADA DE EMERGENCIA ACTIVADA")
                return True
            else:
                print(f"✗ Error en parada de emergencia: {result['message']}")
                return False
        except Exception as e:
            print(f"✗ Error en parada de emergencia: {e}")
            return False
    
    def control_motor(self, motor_id: int, power: float) -> bool:
        """
        Controlar un motor específico
        
        Args:
            motor_id: ID del motor (1-6)
            power: Potencia del motor (-100 a 100)
            
        Returns:
            bool: True si el comando fue exitoso
        """
        if not self._check_session():
            return False
            
        try:
            result = self.server.controlMotor(self.session_token, motor_id, power)
            if result['success']:
                print(f"✓ Motor {motor_id} configurado a potencia {power}%")
                return True
            else:
                print(f"✗ Error controlando motor: {result['message']}")
                return False
        except Exception as e:
            print(f"✗ Error en control de motor: {e}")
            return False
    
    def control_effector(self, action: str, value: float = 0.0) -> bool:
        """
        Controlar efector final
        
        Args:
            action: Acción a realizar (open, close, rotate, etc.)
            value: Valor del parámetro (opcional)
            
        Returns:
            bool: True si el comando fue exitoso
        """
        if not self._check_session():
            return False
            
        try:
            result = self.server.controlEffector(self.session_token, action, value)
            if result['success']:
                print(f"✓ Efector: {action} (valor: {value})")
                return True
            else:
                print(f"✗ Error controlando efector: {result['message']}")
                return False
        except Exception as e:
            print(f"✗ Error en control de efector: {e}")
            return False
    
    def _check_session(self) -> bool:
        """Verificar si hay una sesión activa"""
        if not self.session_token:
            print("✗ No hay sesión activa. Usa 'login' primero.")
            return False
        return True
    
    def print_status(self):
        """Imprimir estado actual del robot"""
        status = self.get_robot_status()
        if status:
            print("\n" + "="*50)
            print("           ESTADO DEL ROBOT 3DF")
            print("="*50)
            print(f"Conectado: {'SÍ' if status['connected'] else 'NO'}")
            print(f"Modo de trabajo: {status['workMode']}")
            print(f"Sistema coordenadas: {status['coordinateSystem']}")
            print(f"Motores habilitados: {'SÍ' if status['motorsEnabled'] else 'NO'}")
            print(f"En movimiento: {'SÍ' if status['isMoving'] else 'NO'}")
            print(f"Efector activo: {'SÍ' if status['effectorActive'] else 'NO'}")
            print(f"Posición actual: ({status['position']['x']:.2f}, {status['position']['y']:.2f}, {status['position']['z']:.2f})")
            print("="*50)

class RobotCLI:
    """Interfaz de línea de comandos para el Robot 3DF"""
    
    def __init__(self, client: RobotClient):
        self.client = client
        self.running = True
        
        # Comandos disponibles
        self.commands = {
            'help': self.show_help,
            'h': self.show_help,
            'login': self.login,
            'logout': self.logout,
            'status': self.status,
            'move': self.move,
            'home': self.home,
            'stop': self.emergency_stop,
            'motor': self.motor,
            'effector': self.effector,
            'exit': self.exit_cli,
            'quit': self.exit_cli,
        }
    
    def run(self):
        """Ejecutar CLI interactiva"""
        print("\n" + "="*60)
        print("        CLIENTE ROBOT 3DF - INTERFAZ INTERACTIVA")
        print("="*60)
        print("Escribe 'help' para ver comandos disponibles")
        print("Usa 'login <usuario> <contraseña>' para autenticarte")
        print("="*60)
        
        while self.running:
            try:
                # Mostrar prompt
                prompt = f"robot3df"
                if self.client.username:
                    prompt += f" [{self.client.username}]"
                prompt += "> "
                
                # Leer comando
                command_line = input(prompt).strip()
                
                if not command_line:
                    continue
                    
                # Parsear comando
                parts = command_line.split()
                command = parts[0].lower()
                args = parts[1:]
                
                # Ejecutar comando
                if command in self.commands:
                    self.commands[command](args)
                else:
                    print(f"✗ Comando desconocido: {command}")
                    print("Escribe 'help' para ver comandos disponibles")
                    
            except KeyboardInterrupt:
                print("\n\n¡Adiós!")
                self.running = False
            except EOFError:
                print("\n\n¡Adiós!")
                self.running = False
    
    def show_help(self, args):
        """Mostrar ayuda"""
        print("\nComandos disponibles:")
        print("  login <usuario> <contraseña>  - Autenticarse en el servidor")
        print("  logout                        - Cerrar sesión")
        print("  status                        - Mostrar estado del robot")
        print("  move <x> <y> <z> [velocidad]  - Mover robot a posición")
        print("  home                          - Mover robot a posición home")
        print("  stop                          - Parada de emergencia")
        print("  motor <id> <potencia>         - Controlar motor específico")
        print("  effector <acción> [valor]     - Controlar efector")
        print("  help                          - Mostrar esta ayuda")
        print("  exit/quit                     - Salir del programa")
        print("\nEjemplos:")
        print("  login admin admin")
        print("  move 10 20 30 75")
        print("  motor 1 50")
        print("  effector open")
    
    def login(self, args):
        """Comando login"""
        if len(args) < 2:
            username = input("Usuario: ")
            password = getpass.getpass("Contraseña: ")
        else:
            username = args[0]
            password = args[1]
        
        self.client.authenticate(username, password)
    
    def logout(self, args):
        """Comando logout"""
        self.client.logout()
    
    def status(self, args):
        """Comando status"""
        self.client.print_status()
    
    def move(self, args):
        """Comando move"""
        if len(args) < 3:
            print("✗ Uso: move <x> <y> <z> [velocidad]")
            return
        
        try:
            x = float(args[0])
            y = float(args[1])
            z = float(args[2])
            speed = float(args[3]) if len(args) > 3 else 50.0
            
            self.client.move_robot(x, y, z, speed)
        except ValueError:
            print("✗ Error: Coordenadas y velocidad deben ser números")
    
    def home(self, args):
        """Comando home"""
        self.client.home_robot()
    
    def emergency_stop(self, args):
        """Comando stop"""
        self.client.emergency_stop()
    
    def motor(self, args):
        """Comando motor"""
        if len(args) < 2:
            print("✗ Uso: motor <id> <potencia>")
            return
        
        try:
            motor_id = int(args[0])
            power = float(args[1])
            self.client.control_motor(motor_id, power)
        except ValueError:
            print("✗ Error: ID del motor debe ser entero, potencia debe ser número")
    
    def effector(self, args):
        """Comando effector"""
        if len(args) < 1:
            print("✗ Uso: effector <acción> [valor]")
            return
        
        action = args[0]
        value = float(args[1]) if len(args) > 1 else 0.0
        self.client.control_effector(action, value)
    
    def exit_cli(self, args):
        """Comando exit"""
        print("¡Hasta luego!")
        self.running = False

def main():
    """Función principal"""
    parser = argparse.ArgumentParser(
        description="Cliente Python XML-RPC para Robot 3DF",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Ejemplos de uso:
  %(prog)s                          # Conectar a localhost:8080
  %(prog)s -s http://192.168.1.100:8081  # Conectar a servidor remoto
  %(prog)s --help                   # Mostrar ayuda completa
        """
    )
    
    parser.add_argument(
        '-s', '--server', 
        default='http://localhost:8080',
        help='URL del servidor XML-RPC (default: http://localhost:8080)'
    )
    
    parser.add_argument(
        '-u', '--username',
        help='Usuario para autenticación automática'
    )
    
    parser.add_argument(
        '-p', '--password',
        help='Contraseña para autenticación automática'
    )
    
    parser.add_argument(
        '--status',
        action='store_true',
        help='Mostrar estado del robot y salir'
    )
    
    parser.add_argument(
        '--version',
        action='version',
        version='Cliente Robot 3DF v1.0.0'
    )
    
    args = parser.parse_args()
    
    # Crear cliente
    print(f"Conectando a servidor: {args.server}")
    client = RobotClient(args.server)
    
    # Autenticación automática si se proporcionan credenciales
    if args.username and args.password:
        if not client.authenticate(args.username, args.password):
            sys.exit(1)
    
    # Modo status y salir
    if args.status:
        if not client.session_token:
            print("✗ Necesitas autenticarte para ver el estado")
            sys.exit(1)
        client.print_status()
        sys.exit(0)
    
    # Iniciar CLI interactiva
    cli = RobotCLI(client)
    
    try:
        cli.run()
    finally:
        # Cerrar sesión al salir
        if client.session_token:
            client.logout()

if __name__ == "__main__":
    main()