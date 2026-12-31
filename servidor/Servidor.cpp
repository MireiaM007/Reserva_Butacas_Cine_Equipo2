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
    Conexion conexion(std::move(socket));                // toma el socket del cliente (solo vive en este hilo)
    std::string quien = conexion.descripcion();          // guarda ip:puerto para los mensajes de consola
    mostrar("Conectado: " + quien);                      // registra la nueva conexion en std::cout con mutex

    std::string nombre;                                  // nombre del cliente una vez aceptado su HELLO
    std::string linea;                                   // almacenara cada linea leida sin el '\n'
    bool demasiadoLarga = false;                         // indica si la linea supero MAX_LINEA (200 chars)

    // Fase 1: identificacion obligatoria con HELLO antes de aceptar otras ordenes
    while (nombre.empty()) {                             // repite hasta recibir un HELLO valido o desconectar
        if (!conexion.leerLinea(linea, demasiadoLarga)) { // lee la siguiente linea usando framing (Tema 12)
            if (demasiadoLarga) {                        // si se llenaron los 200 caracteres sin '\n'
                conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND})); // responde ERROR BAD_COMMAND
            }
            mostrar("Desconectado antes de HELLO: " + quien); // avisa en consola del cierre sin identificarse
            return;                                      // termina el hilo sin tumbar el servidor (Req. 7)
        }

        std::vector<std::string> partes = protocolo::partir(linea); // separa la linea por espacios en tokens
        if (partes.empty()) {                            // si el cliente envio una linea vacia o solo espacios
            conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND})); // responde ERROR BAD_COMMAND
            continue;                                    // vuelve a esperar otra linea
        }

        if (partes[0] == protocolo::QUIT) {              // si el cliente decide salir antes de identificarse
            conexion.enviar(protocolo::BYE);             // responde BYE segun el protocolo
            mostrar("Salio antes de HELLO: " + quien);   // registra la salida en consola
            return;                                      // termina este hilo limpiamente
        }

        if (partes[0] != protocolo::HELLO) {             // cualquier peticion distinta de HELLO antes de entrar
            conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::NO_NAME})); // responde ERROR NO_NAME
            continue;                                    // vuelve a pedir HELLO
        }

        if (partes.size() != 2) {                        // HELLO debe tener exactamente una palabra como nombre
            conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND})); // responde ERROR BAD_COMMAND
            continue;                                    // vuelve a pedir HELLO
        }

        if (!_clientes.anadir(partes[1], conexion)) {    // comprueba y anade el nombre en un solo paso atomico (Req. 4)
            conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::NAME_TAKEN, partes[1]})); // avisa de nombre repetido
            continue;                                    // deja que el cliente pruebe con otro nombre
        }

        nombre = partes[1];                              // guarda el nombre ya reservado en ListaClientes
        if (!conexion.enviar(protocolo::unir({protocolo::WELCOME, nombre}))) { // envia WELCOME <nombre>
            break;                                       // si falla el envio, sale para limpiar la lista
        }
        mostrar("Identificado: " + nombre + " (" + quien + ")"); // registra el alta del cliente en consola
    }

    // TODO (siguiente commit): fase 2 - bucle de peticiones, QUIT y mensaje de desconexion.

    if (!nombre.empty()) {                               // si llego a registrarse en ListaClientes
        _clientes.quitar(nombre);                        // lo quita ANTES de destruir la variable local conexion
    }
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
