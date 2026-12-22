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
    // TODO: framing (anadir protocolo::FIN_LINEA) y requisito de concurrencia 5
    //       ("Escritura en un socket protegida").
    return false;
}

std::string Conexion::descripcion() {
    // TODO: "ip:puerto" del otro extremo, sin excepciones (con asio::error_code).
    return "desconocido";
}
