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
    // Editamos la funcion enviar de la clase ClienteCine
    std::string mensaje = texto + protocolo::FIN_LINEA;
    asio::error_code error;
    // Creamos el error code para guardar codigos de error. Ahora esta vacia
    asio::write(_socket, asio::buffer(mensaje), error);
    // Envia el mensaje que esta en mensaje mediante el socket al servidor. Si falla se crea un error.
    return !error;
}

// Esta función lee del servidor hasta tener una línea completa y la guarda en "linea".
// Devuelve true si ha conseguido una línea entera y false si se cerró la conexión
// o si algo falló. "linea" se pasa con "&" para poder cambiarla desde dentro y que
// quien llama vea el resultado; no es una simple copia que se pierda al terminar.
bool ClienteCine::leerLinea(std::string& linea) {
    asio::error_code error;
    //Esto lee hasta que llega a un salto de linea o que se llene el buffer
    std::size_t leidos = asio::read_until(
        _socket, asio::dynamic_buffer(_buffer, protocolo::MAX_LINEA),
        protocolo::FIN_LINEA, error);
    // Si hubo error o no se leyó nada, devuelvo false.
    if (error || leidos == 0) return false;

    // Copio en "linea" lo justo desde el principio de la caja (_buffer) hasta los caracteres leídos.
    // assign(caja, desde, cuántos) coge un trozo sin borrar todavía el original.
    linea.assign(_buffer, 0, leidos);
    // Ahora borro de la caja ese trozo ya usado.
    _buffer.erase(0, leidos);

    if (linea.size() >= protocolo::FIN_LINEA.size()) {
        // Borro desde la posición del final menos el tamaño del salto de línea
        // y sin indicar cuántos caracteres, lo que significa "quita lo que queda hasta el final".
        linea.erase(linea.size() - protocolo::FIN_LINEA.size());
    }
    return true;
}


void ClienteCine::recibir() {
    while (true) {
        // Aquí guardaré la línea que consiga leer del servidor, ya sin el salto de línea.
        std::string linea;
        // Intento leer la siguiente línea. Si leerLinea devuelve false, es que no se puede
        // seguir leyendo (conexión cerrada, error, línea demasiado larga...).
        if (!leerLinea(linea)) {
            _consola.escribir("Se ha perdido la conexion con el servidor");
            // Salgo de la función y, por tanto, del bucle. Este hilo habrá terminado.
            return;
        }

        std::vector<std::string> partes = protocolo::partir(linea);
        // Si la línea estaba vacía o solo tenía espacios, no hay nada que tratar;
        // "continue" salta directamente a la siguiente vuelta del bucle.
        if (partes.empty()) continue;
        // Llamo a tratarMensaje, que decide qué hacer según el primer trozo de la línea
        tratarMensaje(partes);
        // Si la primera palabra es BYE, el servidor se está despidiendo. tratarMensaje ya
        // ha escrito "Hasta pronto"; ahora salgo del bucle para que este hilo acabe.
        if (partes[0] == protocolo::BYE) return;
    }
}  // Fin de recibir. (El bucle solo se rompe con los return de arriba).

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
        std::string respuesta;
        if (!enviar(protocolo::unir({protocolo::HELLO, palabras[0]})) || !leerLinea(respuesta)) {
            _consola.escribir("Se ha perdido la conexion");
            return;
        }
        std::vector<std::string> partes = protocolo::partir(respuesta);
        if (!partes.empty() && partes[0] == protocolo::WELCOME) break;
        _consola.escribir(explicarError(partes));
    }

    // 3. Lanzar el hilo receptor y pedir la lista de sesiones.
    // Creamos un segundo hilo que ejecutará la función recibir() de este mismo objeto.
    // "this" significa "este cliente en concreto"; así el hilo sabe de qué datos y de qué
    // funciones tiene que estar pendiente. Desde este momento, este hilo lee el servidor
    // sin parar mientras el principal sigue atendiendo el teclado. Cada uno hace su trabajo.
    std::thread hiloReceptor(&ClienteCine::recibir, this);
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

    // El hilo receptor termina al recibir BYE o al cerrarse la conexión. Aquí esperamos
    // a que acabe de verdad antes de destruir el cliente. Si no esperáramos, el programa
    // podría cerrar mientras el otro hilo todavía intenta usar cosas que ya no existen.
    hiloReceptor.join();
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
    } else if (orden == ordenes::SALIR) {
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
