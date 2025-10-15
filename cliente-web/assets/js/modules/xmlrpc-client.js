/**
 * Cliente XML-RPC para comunicación con el servidor del robot
 * Maneja las llamadas RPC y la serialización/deserialización de datos
 */

class XMLRPCClient {
    constructor(serverUrl) {
        this.serverUrl = serverUrl;
        this.sessionToken = null;
    }

    /**
     * Realiza una llamada XML-RPC al servidor
     * @param {string} method - Nombre del método a llamar
     * @param {Array} params - Parámetros del método
     * @returns {Promise} - Promise con la respuesta del servidor
     */
    async call(method, params = []) {
        try {
            const payload = this.buildXMLRPCPayload(method, params);
            
            const response = await fetch(this.serverUrl, {
                method: 'POST',
                headers: {
                    'Content-Type': 'text/xml',
                    'User-Agent': 'Robot3DF-WebClient/1.0'
                },
                body: payload
            });

            if (!response.ok) {
                throw new Error(`HTTP Error: ${response.status} ${response.statusText}`);
            }

            const xmlText = await response.text();
            return this.parseXMLRPCResponse(xmlText);
            
        } catch (error) {
            console.error('XML-RPC call failed:', error);
            throw new Error(`Llamada RPC falló: ${error.message}`);
        }
    }

    /**
     * Construye el payload XML-RPC
     */
    buildXMLRPCPayload(method, params) {
        let paramsXML = '';
        
        if (params && params.length > 0) {
            const paramValues = params.map(param => this.valueToXML(param)).join('');
            paramsXML = `<params>${paramValues}</params>`;
        }

        return `<?xml version="1.0" encoding="UTF-8"?>
<methodCall>
    <methodName>${method}</methodName>
    ${paramsXML}
</methodCall>`;
    }

    /**
     * Convierte un valor JavaScript a XML-RPC
     */
    valueToXML(value) {
        let xmlValue = '';
        
        if (typeof value === 'string') {
            xmlValue = `<string>${this.escapeXML(value)}</string>`;
        } else if (typeof value === 'number') {
            if (Number.isInteger(value)) {
                xmlValue = `<int>${value}</int>`;
            } else {
                xmlValue = `<double>${value}</double>`;
            }
        } else if (typeof value === 'boolean') {
            xmlValue = `<boolean>${value ? 1 : 0}</boolean>`;
        } else if (Array.isArray(value)) {
            const arrayData = value.map(item => `<value>${this.valueToXML(item)}</value>`).join('');
            xmlValue = `<array><data>${arrayData}</data></array>`;
        } else if (typeof value === 'object' && value !== null) {
            const structMembers = Object.keys(value).map(key => 
                `<member><name>${key}</name><value>${this.valueToXML(value[key])}</value></member>`
            ).join('');
            xmlValue = `<struct>${structMembers}</struct>`;
        }
        
        return `<param><value>${xmlValue}</value></param>`;
    }

    /**
     * Parsea la respuesta XML-RPC del servidor
     */
    parseXMLRPCResponse(xmlText) {
        const parser = new DOMParser();
        const xmlDoc = parser.parseFromString(xmlText, 'text/xml');
        
        // Verificar si hay errores de parseo
        if (xmlDoc.getElementsByTagName('parsererror').length > 0) {
            throw new Error('Error parsing XML response');
        }

        // Verificar si es una respuesta de error
        const faultElement = xmlDoc.getElementsByTagName('fault')[0];
        if (faultElement) {
            const faultValue = this.parseValue(faultElement.getElementsByTagName('value')[0]);
            throw new Error(`RPC Fault: ${faultValue.faultString} (Code: ${faultValue.faultCode})`);
        }

        // Parsear respuesta exitosa
        const valueElement = xmlDoc.getElementsByTagName('value')[0];
        if (valueElement) {
            return this.parseValue(valueElement);
        }

        throw new Error('Invalid XML-RPC response format');
    }

    /**
     * Parsea un elemento value de XML-RPC
     */
    parseValue(valueElement) {
        const children = valueElement.children;
        
        if (children.length === 0) {
            // Valor string sin tipo explícito
            return valueElement.textContent;
        }

        const typeElement = children[0];
        const typeName = typeElement.tagName.toLowerCase();

        switch (typeName) {
            case 'string':
                return typeElement.textContent;
            case 'int':
            case 'i4':
                return parseInt(typeElement.textContent);
            case 'double':
                return parseFloat(typeElement.textContent);
            case 'boolean':
                return typeElement.textContent === '1';
            case 'array':
                const dataElement = typeElement.getElementsByTagName('data')[0];
                const arrayValues = Array.from(dataElement.getElementsByTagName('value'));
                return arrayValues.map(val => this.parseValue(val));
            case 'struct':
                const struct = {};
                const members = typeElement.getElementsByTagName('member');
                Array.from(members).forEach(member => {
                    const name = member.getElementsByTagName('name')[0].textContent;
                    const value = this.parseValue(member.getElementsByTagName('value')[0]);
                    struct[name] = value;
                });
                return struct;
            default:
                return typeElement.textContent;
        }
    }

    /**
     * Escapa caracteres especiales para XML
     */
    escapeXML(str) {
        return str.replace(/[<>&'"]/g, function(c) {
            switch (c) {
                case '<': return '&lt;';
                case '>': return '&gt;';
                case '&': return '&amp;';
                case "'": return '&apos;';
                case '"': return '&quot;';
            }
        });
    }

    /**
     * Métodos específicos del robot
     */
    
    // Autenticación
    async authenticate(username, password) {
        return await this.call('authenticate', [username, password]);
    }

    // Control de conexión del robot
    async connectRobot() {
        return await this.call('robot.connect', [this.sessionToken]);
    }

    async disconnectRobot() {
        return await this.call('robot.disconnect', [this.sessionToken]);
    }

    // Control de motores
    async enableMotors() {
        return await this.call('robot.enableMotors', [this.sessionToken]);
    }

    async disableMotors() {
        return await this.call('robot.disableMotors', [this.sessionToken]);
    }

    // Movimiento del robot
    async moveToPosition(x, y, z, velocity = null) {
        const params = [this.sessionToken, x, y, z];
        if (velocity !== null) {
            params.push(velocity);
        }
        return await this.call('robot.moveTo', params);
    }

    async moveToHome() {
        return await this.call('robot.moveHome', [this.sessionToken]);
    }

    // Control del efector final
    async activateEffector() {
        return await this.call('robot.activateEffector', [this.sessionToken]);
    }

    async deactivateEffector() {
        return await this.call('robot.deactivateEffector', [this.sessionToken]);
    }

    // Estado del robot
    async getRobotStatus() {
        return await this.call('robot.getStatus', [this.sessionToken]);
    }

    async getPosition() {
        return await this.call('robot.getPosition', [this.sessionToken]);
    }

    // Modo de trabajo
    async setWorkMode(mode, coordinate_system) {
        return await this.call('robot.setWorkMode', [this.sessionToken, mode, coordinate_system]);
    }

    // Archivos G-Code
    async uploadGCodeFile(filename, content) {
        return await this.call('files.upload', [this.sessionToken, filename, content]);
    }

    async listGCodeFiles() {
        return await this.call('files.list', [this.sessionToken]);
    }

    async executeGCodeFile(filename) {
        return await this.call('robot.executeFile', [this.sessionToken, filename]);
    }

    async deleteGCodeFile(filename) {
        return await this.call('files.delete', [this.sessionToken, filename]);
    }

    // Reportes
    async getUserReport() {
        return await this.call('reports.getUserReport', [this.sessionToken]);
    }

    async getAdminReport(filters = {}) {
        return await this.call('reports.getAdminReport', [this.sessionToken, filters]);
    }

    async getServerLog(filters = {}) {
        return await this.call('reports.getServerLog', [this.sessionToken, filters]);
    }

    // Administración (solo admin)
    async enableRemoteAccess() {
        return await this.call('admin.enableRemoteAccess', [this.sessionToken]);
    }

    async disableRemoteAccess() {
        return await this.call('admin.disableRemoteAccess', [this.sessionToken]);
    }

    async listCommands() {
        return await this.call('robot.listCommands', [this.sessionToken]);
    }
}

export default XMLRPCClient;