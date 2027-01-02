#include "Conexion.h"

#include "Protocolo.h"

Conexion::Conexion(asio::ip::tcp::socket socket) : _socket(std::move(socket)) {
}

bool Conexion::leerLinea(std::string& linea, bool& demasiadoLarga) {
    demasiadoLarga = false;
    asio::error_code error;

    // Lee hasta que en _buffer haya un '\n'. Devuelve cuantos bytes
    // ocupa la primera linea, contando el '\n'.
    std::size_t n = asio::read_until(_socket,
        asio::dynamic_buffer(_buffer, protocolo::MAX_LINEA), protocolo::FIN_LINEA, error);

    if (!error) {
        linea = _buffer.substr(0, n - 1);   // la orden, sin el '\n'
        _buffer.erase(0, n);                // la quitamos del buffer
        return true;
    }

    if (error == asio::error::not_found) {  // se han llenado los 200 sin '\n'
        demasiadoLarga = true;
    }
    return false;
}

bool Conexion::enviar(const std::string& texto) {
    std::lock_guard<std::mutex> cerrojo(_mutexEnvio);   // solo escribe un hilo a la vez
    asio::error_code error;

    std::string mensaje = texto + protocolo::FIN_LINEA;  // la respuesta, con el '\n'
    // Ninguna linea puede pasar de 200 caracteres. Si pasa, la recortamos.
    if (mensaje.size() > protocolo::MAX_LINEA) {
        mensaje = mensaje.substr(0, protocolo::MAX_LINEA - 1) + protocolo::FIN_LINEA;
    }
    asio::write(_socket, asio::buffer(mensaje), error);

    if (!error) {
        return true;
    }
    return false;
}

std::string Conexion::descripcion() {
    asio::error_code error;
    asio::ip::tcp::endpoint extremo = _socket.remote_endpoint(error);   // el otro extremo

    if (!error) {
        return extremo.address().to_string() + ":" + std::to_string(extremo.port());
    }
    return "desconocido";
}