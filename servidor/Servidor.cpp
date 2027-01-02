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

        if (partes[0] == protocolo::QUIT) {              // salida antes de identificarse
            if (partes.size() != 1) {
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) return;
                continue;
            }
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
            _clientes.quitar(nombre);                    // si falla el envio, libera el nombre antes de destruir conexion
            mostrar("Desconectado al enviar WELCOME: " + nombre + " (" + quien + ")"); // registra el cierre
            return;                                      // termina el hilo sin entrar en el bucle de peticiones
        }
        mostrar("Identificado: " + nombre + " (" + quien + ")"); // registra el alta del cliente en consola
    }

    // Fase 2: bucle principal de peticiones hasta QUIT o desconexion
    while (true) {                                       // atiende una peticion por iteracion
        if (!conexion.leerLinea(linea, demasiadoLarga)) { // lee la siguiente linea del cliente (Tema 12)
            if (demasiadoLarga) {                        // si la linea supero protocolo::MAX_LINEA (200 chars)
                conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND})); // avisa ERROR BAD_COMMAND
            }
            break;                                       // sale del bucle para limpiar y cerrar el hilo (Req. 7)
        }

        std::vector<std::string> partes = protocolo::partir(linea); // divide la linea en tokens separados por espacio
        if (partes.empty()) {                            // si llego una linea vacia o solo espacios
            if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) { // responde ERROR BAD_COMMAND
                break;                                   // si ya no se puede escribir, termina la sesion
            }
            continue;                                    // sigue esperando la siguiente peticion
        }

        if (partes[0] == protocolo::QUIT) {              // salida ordenada
            if (partes.size() != 1) {
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) break;
                continue;
            }
            conexion.enviar(protocolo::BYE);             // responde BYE segun el protocolo
            break;                                       // sale del bucle para quitar al cliente de la lista
        }

        if (!tratarPeticion(conexion, nombre, partes)) { // delega SESSIONS, MAP, RESERVE, CANCEL (Sesion 2)
            break;                                       // si tratarPeticion devuelve false, ya no se puede escribir
        }
    }

    _clientes.quitar(nombre);                            // quita al cliente ANTES de destruir la variable local conexion
    mostrar("Desconectado: " + nombre + " (" + quien + ")"); // registra la desconexion (sus reservas se mantienen)
}

bool Servidor::tratarPeticion(Conexion& conexion, const std::string& nombre,
                              const std::vector<std::string>& partes) {
    // Esto en principio no pasa porque atender ya salta las lineas vacias, pero si llegara
    // una lista vacia respondo BAD_COMMAND y ya.
    if (partes.empty()) {
        return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
    }

    // partes[0] es la orden. Uso & para no copiar el texto, solo le pongo un nombre corto.
    const std::string& orden = partes[0];

    // Si piden SESSIONS...
    if (orden == protocolo::SESSIONS) {
        // SESSIONS no lleva nada detras. Si viene con mas palabras, esta mal escrita.
        if (partes.size() != 1) {
            // Mando el error y devuelvo si se pudo enviar (true) o no (false).
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }
        // Pido a Cine la lista de sesiones. Me devuelve una copia con todas.
        std::vector<DatosSesion> sesiones = _cine.sesiones();
        // Recorro las sesiones una a una y monto una linea SESSION por cada una.
        // El titulo puede tener espacios; como va al final, se manda entero sin problema.
        for (const DatosSesion& sesion : sesiones) {
            // Uno SESSION, el id, la hora y el titulo con espacios en medio.
            std::string respuesta =
                protocolo::unir({protocolo::SESSION, sesion.id, sesion.hora, sesion.titulo});
            // Si falla el envio devuelvo false para que atender corte con este cliente.
            if (!conexion.enviar(respuesta)) return false;
        }
        // Cuando ya he mandado todas las sesiones, mando END para decir que se acabo.
        return conexion.enviar(protocolo::END);
    }

    // Si piden MAP...
    if (orden == protocolo::MAP) {
        // MAP tiene que ser "MAP" y la sesion, ni una palabra mas ni una menos.
        if (partes.size() != 2) {
            // Error de sintaxis y devuelvo si se pudo enviar.
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }
        // La sesion que quiere ver es la segunda palabra.
        const std::string& sesion = partes[1];
        // Aqui Cine me dejara los 80 caracteres del mapa. Le paso tambien el nombre
        // para que ponga "M" en sus butacas y "X" en las de los demas.
        std::string mapa;
        Resultado r = _cine.mapa(sesion, nombre, mapa);
        // Si Cine dice que no, saco el texto del error con textoError y lo mando.
        if (!r.correcto) return conexion.enviar(textoError(r, sesion));
        // Si todo va bien, mando MAP, la sesion y el mapa juntos.
        return conexion.enviar(protocolo::unir({protocolo::MAP, sesion, mapa}));
    }

    // Si piden RESERVE o CANCEL...
    if (orden == protocolo::RESERVE || orden == protocolo::CANCEL) {
        // Como minimo tienen que venir la orden y la sesion, o sea, 2 palabras. Si no,
        // la orden esta mal. Si vienen sin butacas, ya lo mirara Cine y dira BAD_SEAT.
        if (partes.size() < 2) {
            // Respondo BAD_COMMAND y devuelvo si se pudo enviar.
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }
        // La sesion es la segunda palabra. Las butacas son todo lo que venga despues:
        // en "RESERVE S1 F5 F6", resto(partes, 2) saca {"F5", "F6"}.
        const std::string& sesion = partes[1];
        std::vector<std::string> butacas = protocolo::resto(partes, 2);
        // Esto es como un if en una linea: si la orden es RESERVE vale true y si no false.
        const bool esReserva = (orden == protocolo::RESERVE);
        // Llamo a Cine. Si es reserva uso reservar y si no cancelar. Dentro se comprueba
        // todo con su candado y se guarda el fichero. Al volver, el candado ya esta suelto.
        Resultado r = esReserva ? _cine.reservar(sesion, butacas, nombre)
                                : _cine.cancelar(sesion, butacas, nombre);
        // Si no se pudo hacer, convierto el motivo en un ERROR y lo mando. No aviso a nadie
        // porque no se ha cambiado ninguna butaca.
        if (!r.correcto) return conexion.enviar(textoError(r, sesion));

        // Si ha ido bien, monto la respuesta OK con la orden y la sesion y le anado las butacas.
        std::vector<std::string> respuesta = {protocolo::OK, orden, sesion};
        respuesta.insert(respuesta.end(), butacas.begin(), butacas.end());
        // Se la mando a quien lo pidio y guardo si se pudo enviar o no.
        bool contestado = conexion.enviar(protocolo::unir(respuesta));

        // Ahora toca avisar a los demas. El aviso es TAKEN si se reservo o FREED si se cancelo.
        // Lo hago ahora porque Cine ya ha soltado su candado y asi no hay riesgo de bloquearse.
        std::vector<std::string> aviso = {esReserva ? protocolo::TAKEN : protocolo::FREED, sesion};
        aviso.insert(aviso.end(), butacas.begin(), butacas.end());
        // Anado las butacas al aviso y lo mando a todos menos a "nombre", que es el que
        // acaba de hacer la operacion y ya tiene su OK.
        _clientes.difundir(protocolo::unir(aviso), nombre);
        // Devuelvo si se pudo mandar el OK. Si fue false, atender cerrara este cliente.
        return contestado;
    }

    // Si la orden no es ninguna de estas, no la entiendo: ERROR BAD_COMMAND.
    return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
}  // Fin de tratarPeticion.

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
