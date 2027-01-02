#include "ClienteCine.h"

#include <iostream>
#include <thread>

#include "Ordenes.h"
#include "Protocolo.h"

ClienteCine::ClienteCine(const std::string& servidor, unsigned short puerto)
    : _servidor(servidor), _puerto(puerto), _socket(_contexto) {
}

// ---- POR HACER -------------------------------------------------------------

bool ClienteCine::enviar(const std::string& texto) {
    // Le pego el salto de linea al final. Es como pulsar Enter: asi el servidor sabe
    // donde acaba el mensaje y no se queda esperando a que lleguen mas letras.
    std::string mensaje = texto + protocolo::FIN_LINEA;
    // Aqui se queda apuntado si hay algun fallo al enviar. Si lo hay, el programa no se cae.
    asio::error_code error;
    // Mando el mensaje entero por el socket. Si sale mal, el error se guarda en "error".
    asio::write(_socket, asio::buffer(mensaje), error);
    // Si no hay error devuelvo true y si lo hay devuelvo false.
    // El signo ! es "no", asi que !error se lee como "no hay error".
    return !error;
}

// Lee una linea que llega del servidor y la mete en "linea". Devuelve true si la ha
// leido entera y false si se ha cerrado la conexion o ha fallado algo.
// El & de "linea" es para cambiarla de verdad desde aqui dentro, no para gastar una copia.
bool ClienteCine::leerLinea(std::string& linea) {
    // Aqui apunto si hay algun problema al leer.
    asio::error_code error;
    // read_until se queda esperando a que llegue el salto de linea. Lo que va llegando
    // se guarda en _buffer, que es como una caja, y no dejamos que pase de 200 caracteres.
    // "leidos" es lo que ha usado de esa caja, contando tambien el salto de linea.
    std::size_t leidos = asio::read_until(
        _socket, asio::dynamic_buffer(_buffer, protocolo::MAX_LINEA),
        protocolo::FIN_LINEA, error);
    // Si hubo error o no se leyo nada, no tengo linea que devolver.
    if (error || leidos == 0) return false;

    // Paso a "linea" lo que acabamos de leer, empezando por el principio de la caja.
    linea.assign(_buffer, 0, leidos);
    // Ya he copiado esa parte, asi que la quito de la caja. Si detras habia llegado
    // el principio de otra linea, se queda ahi para la proxima vez.
    _buffer.erase(0, leidos);

    // Para quien me llama, la linea no tiene que llevar el salto de linea del final.
    // Miro antes que haya al menos un caracter, por si acaso.
    if (linea.size() >= protocolo::FIN_LINEA.size()) {
        // Quito el ultimo caracter, que es justo el salto de linea.
        linea.erase(linea.size() - protocolo::FIN_LINEA.size());
    }
    // Todo ha ido bien, asi que devuelvo true.
    return true;
}

void ClienteCine::recibir() {
    // TODO: hilo receptor. Leer lineas hasta BYE o hasta que se cierre la conexion;
    //       cada linea se separa con protocolo::partir y se pasa a tratarMensaje.
    //       Si se cierra la conexion, avisar con _consola.
}

// ---- YA HECHO (salvo los dos TODO de ejecutar) -----------------------------

void ClienteCine::ejecutar() {
    // 1. Conectar.
    asio::error_code error;
    asio::ip::tcp::resolver resolver(_contexto);
    asio::ip::tcp::resolver::results_type destinos =
        resolver.resolve(_servidor, std::to_string(_puerto), error);
    if (!error) asio::connect(_socket, destinos, error);
    if (error) {
        _consola.escribir("No se puede conectar con " + _servidor + ":" + std::to_string(_puerto));
        return;
    }

    // 2. Pedir el nombre hasta que el servidor lo acepte.
    //    Todavia no hay hilo receptor: el hilo principal lee la respuesta.
    while (true) {
        _consola.escribir("Tu nombre (una palabra):");
        std::string nombre;
        if (!std::getline(std::cin, nombre)) return;
        std::vector<std::string> palabras = protocolo::partir(nombre);
        if (palabras.size() != 1) continue;
        std::string saludo = protocolo::unir({protocolo::HELLO, palabras[0]});
        std::string posibleError = protocolo::unir({protocolo::ERR, protocolo::NAME_TAKEN, palabras[0]});
        if (posibleError.size() + protocolo::FIN_LINEA.size() > protocolo::MAX_LINEA) {
            _consola.escribir("El nombre es demasiado largo");
            continue;
        }
        if (!enviar(saludo)) {
            _consola.escribir("Se ha perdido la conexion");
            return;
        }

        // Un aviso puede llegar entre el alta del nombre y WELCOME.
        // Aun no hay mapa seleccionado; esperamos la respuesta al saludo.
        bool identificado = false;
        while (true) {
            std::string respuesta;
            if (!leerLinea(respuesta)) {
                _consola.escribir("Se ha perdido la conexion");
                return;
            }
            std::vector<std::string> partes = protocolo::partir(respuesta);
            if (partes.empty()) continue;
            if (partes[0] == protocolo::TAKEN || partes[0] == protocolo::FREED) continue;
            if (partes[0] == protocolo::WELCOME && partes.size() == 2 &&
                partes[1] == palabras[0]) {
                identificado = true;
                break;
            }
            if (partes[0] == protocolo::ERR) {
                _consola.escribir(explicarError(partes));
                break;
            }
            _consola.escribir("Respuesta inesperada al identificarse");
            return;
        }
        if (identificado) break;
    }

    // 3. Lanzar el hilo receptor y pedir la lista de sesiones.
    // TODO: lanzar aqui el hilo receptor, que ejecuta recibir().
    enviar(protocolo::SESSIONS);
    mostrarAyuda();

    // 4. Atender las ordenes hasta "salir".
    std::string linea;
    bool seguir = true;
    while (seguir && std::getline(std::cin, linea)) {
        std::vector<std::string> partes = protocolo::partir(linea);
        if (!partes.empty()) seguir = tratarOrden(partes);
    }
    if (seguir) enviar(protocolo::QUIT);   // fin de la entrada (Ctrl+Z / Ctrl+D) sin "salir"

    // TODO: esperar a que termine el hilo receptor (termina al recibir BYE
    //       o al cerrarse la conexion).
}

bool ClienteCine::tratarOrden(const std::vector<std::string>& partes) {
    // Las ordenes en minusculas; sesiones y butacas en mayusculas (f5 -> F5).
    std::string orden = protocolo::minusculas(partes[0]);
    std::vector<std::string> argumentos;
    for (const std::string& p : protocolo::resto(partes, 1)) {
        argumentos.push_back(protocolo::mayusculas(p));
    }

    bool enviado = true;
    if (orden == ordenes::SESIONES && argumentos.empty()) {
        enviado = enviar(protocolo::SESSIONS);
    } else if (orden == ordenes::VER && argumentos.size() == 1) {
        enviado = enviar(protocolo::unir({protocolo::MAP, argumentos[0]}));
    } else if (orden == ordenes::RESERVAR || orden == ordenes::CANCELAR) {
        std::string sesion = _estado.sesionActual();
        if (sesion.empty()) {
            _consola.escribir("Primero elige una sesion con " + ordenes::VER);
        } else if (argumentos.empty()) {
            _consola.escribir("Indica al menos una butaca, por ejemplo: " + orden + " F5");
        } else {
            std::string tipo = (orden == ordenes::RESERVAR) ? protocolo::RESERVE : protocolo::CANCEL;
            enviado = enviar(protocolo::unir({tipo, sesion, protocolo::unir(argumentos)}));
        }
    } else if (orden == ordenes::SALIR && argumentos.empty()) {
        enviar(protocolo::QUIT);
        return false;
    } else {
        mostrarAyuda();
    }

    if (!enviado) {
        _consola.escribir("Se ha perdido la conexion con el servidor");
        return false;
    }
    return true;
}

void ClienteCine::dibujar() {
    std::string mapa = _estado.mapa();
    if (mapa.empty()) return;
    _consola.dibujarMapa(_estado.cabecera(_estado.sesionActual()), mapa,
                         protocolo::FILAS, protocolo::COLUMNAS);
}

void ClienteCine::tratarMensaje(const std::vector<std::string>& partes) {
    const std::string& tipo = partes[0];

    if (tipo == protocolo::SESSION && partes.size() >= 4) {
        // SESSION S1 18:00 Pelicula 1   (el titulo puede tener espacios)
        std::string titulo = protocolo::unir(protocolo::resto(partes, 3));
        _estado.guardarSesion(partes[1], partes[2] + " - " + titulo);
        _consola.escribir("  " + partes[1] + "  " + partes[2] + "  " + titulo);
    } else if (tipo == protocolo::END) {
        // fin de la lista de sesiones: nada que hacer
    } else if (tipo == protocolo::MAP && partes.size() == 3) {
        _estado.ponerMapa(partes[1], partes[2]);
        dibujar();
    } else if (tipo == protocolo::OK && partes.size() >= 4) {
        // OK RESERVE S1 F5 F6   /   OK CANCEL S1 F5
        std::vector<std::string> butacas = protocolo::resto(partes, 3);
        bool reserva = (partes[1] == protocolo::RESERVE);
        _consola.escribir((reserva ? "Reservadas: " : "Canceladas: ") + protocolo::unir(butacas));
        if (_estado.cambiarButacas(partes[2], butacas, reserva ? protocolo::MIA : protocolo::LIBRE)) {
            dibujar();
        }
    } else if ((tipo == protocolo::TAKEN || tipo == protocolo::FREED) && partes.size() >= 3) {
        // TAKEN S1 F5 F6   /   FREED S1 F5
        std::vector<std::string> butacas = protocolo::resto(partes, 2);
        std::string simbolo = (tipo == protocolo::TAKEN) ? protocolo::OCUPADA : protocolo::LIBRE;
        if (_estado.cambiarButacas(partes[1], butacas, simbolo)) dibujar();
    } else if (tipo == protocolo::ERR) {
        _consola.escribir(explicarError(partes));
    } else if (tipo == protocolo::BYE) {
        _consola.escribir("Hasta pronto");
    } else {
        _consola.escribir("Mensaje desconocido: " + protocolo::unir(partes));
    }
}

void ClienteCine::mostrarAyuda() {
    _consola.escribir("Ordenes: " + ordenes::SESIONES + " | " + ordenes::VER + " S1 | " +
                      ordenes::RESERVAR + " F5 F6 | " + ordenes::CANCELAR + " F5 | " +
                      ordenes::SALIR);
}

std::string ClienteCine::explicarError(const std::vector<std::string>& partes) {
    std::string codigo = partes.size() >= 2 ? partes[1] : "";
    std::string detalle = partes.size() >= 3 ? partes[2] : "";
    if (codigo == protocolo::TAKEN) {
        return "La butaca " + detalle + " ya esta ocupada. No se ha reservado ninguna.";
    }
    if (codigo == protocolo::NOT_YOURS) {
        return "La butaca " + detalle + " no es tuya. No se ha cancelado ninguna.";
    }
    if (codigo == protocolo::BAD_SEAT) {
        std::string reglas = "de A1 a H10, como mucho " + std::to_string(protocolo::MAX_BUTACAS);
        if (detalle.empty()) return "Butacas incorrectas (" + reglas + ").";
        return "Butaca incorrecta " + detalle + " (" + reglas + ").";
    }
    if (codigo == protocolo::NO_SESSION) return "No existe la sesion " + detalle;
    if (codigo == protocolo::NAME_TAKEN) return "Ese nombre ya esta en uso. Elige otro.";
    if (codigo == protocolo::NO_NAME) return "Todavia no te has presentado con un nombre.";
    if (codigo == protocolo::BAD_COMMAND) return "El servidor no ha entendido el mensaje.";
    return "Error del servidor: " + protocolo::unir(partes);
}
