#include "Servidor.h"

#include <exception>
#include <iostream>
#include <thread>

#include "Protocolo.h"

// Para leer una peticion:   std::vector<std::string> partes = protocolo::partir(linea);
//                           if (partes[0] == protocolo::RESERVE) ...
// Para montar un mensaje:   protocolo::unir({protocolo::OK, protocolo::RESERVE, sesion, ...})
// Las butacas de RESERVE S1 F5 F6:  protocolo::resto(partes, 2)  ->  {"F5", "F6"}

Servidor::Servidor(unsigned short puerto, Cine& cine)
    : _aceptador(_contexto), _cine(cine) {
    asio::ip::tcp::endpoint extremo(asio::ip::tcp::v4(), puerto);
    _aceptador.open(extremo.protocol());
    _aceptador.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    _aceptador.bind(extremo);
    _aceptador.listen();
}

void Servidor::ejecutar() {
    while (true) {
        asio::error_code error;
        asio::ip::tcp::socket socket(_contexto);
        _aceptador.accept(socket, error);
        if (error) {
            mostrar("Error al aceptar cliente: " + error.message());
            continue;
        }
        std::thread hilo(&Servidor::atender, this, std::move(socket));
        hilo.detach();
    }
}

void Servidor::mostrar(const std::string& texto) {
    std::lock_guard<std::mutex> cerrojo(_mutexConsola);
    std::cout << texto << '\n';
}

void Servidor::atender(asio::ip::tcp::socket socket) {
    // TODO: conversacion con un cliente, de HELLO a QUIT o a la desconexion.
    //       Requisito de concurrencia 7 ("Desconexiones").
}

bool Servidor::tratarPeticion(Conexion& conexion, const std::string& nombre,
                              const std::vector<std::string>& partes) {
    // TODO: SESSIONS, MAP, RESERVE y CANCEL (tabla "Peticiones del cliente").
    //       Los avisos TAKEN y FREED, segun el apartado "Avisos del servidor".
    return false;
}

// ---- YA HECHO -------------------------------------------------------------

std::string Servidor::textoError(const Resultado& r, const std::string& sesion) {
    std::vector<std::string> partes = {protocolo::ERR};
    switch (r.motivo) {
        case Motivo::SinSesion: partes.push_back(protocolo::NO_SESSION); partes.push_back(sesion); break;
        case Motivo::Ocupada:   partes.push_back(protocolo::TAKEN); break;
        case Motivo::NoEsTuya:  partes.push_back(protocolo::NOT_YOURS); break;
        default:                partes.push_back(protocolo::BAD_SEAT); break;
    }
    if (r.motivo != Motivo::SinSesion && !r.butaca.empty()) partes.push_back(r.butaca);
    return protocolo::unir(partes);
}
