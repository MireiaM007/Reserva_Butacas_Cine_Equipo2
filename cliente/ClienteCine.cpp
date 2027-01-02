#include "ClienteCine.h"

#include <iostream>
#include <thread>

#include "Ordenes.h"
#include "Protocolo.h"

ClienteCine::ClienteCine(const std::string& servidor, unsigned short puerto)
    : _servidor(servidor), _puerto(puerto), _socket(_contexto) { //Lo que va después de : inicializa los atributos
}

// ---- Framing e hilo receptor -----------------------------------------------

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
    // Ejecutamos en el hilo receptor. Esto es necesario dado que el hilo
    // principal se queda bloqueado en std::getline esperando una orden o modificacion, y aun asi
    // queremos procesar respuestas y avisos con (TAKEN, FREED, MAP) al instante.
    std::string linea;
    while (leerLinea(linea)) {
        // Separamos la linea en partes segun el protocolo antes de despacharla.
        std::vector<std::string> partes = protocolo::partir(linea);

        // Evitamos leer partes[0] fuera de rango si llegamos a una linea vacia o con espacios.
        if (partes.empty()) {
            continue;
        }

        tratarMensaje(partes);

        // Cierramos de forma limpia solicitando (tras QUIT): asi salimos sin mostrar un aviso de caida.
        if (partes[0] == protocolo::BYE) {
            return;
        }
    }

    // Si leerLinea devuelve false sin haber recibido BYE, asumimos corte de red
    // o cierre inesperado del servidor (o fallo de framing/limite de linea).
    _consola.escribir("Se ha perdido la conexion con el servidor. Escribe " + ordenes::SALIR);
}

void ClienteCine::ejecutar() {
    // 1. Nos conectamos al servidor TCP.
    // Usamos asio::error_code en vez de excepciones para manejar posibles fallos de red de forma rapida y limpia.
    asio::error_code error;
    asio::ip::tcp::resolver resolver(_contexto);
    // Resolvemos host/puerto (p. ej. "127.0.0.1:5555") y conectamos el socket a los destinos validos.
    asio::ip::tcp::resolver::results_type destinos = resolver.resolve(_servidor, std::to_string(_puerto), error);
    if (!error) {
        asio::connect(_socket, destinos, error);
    }

    if (error) {
        _consola.escribir("No se puede conectar con " + _servidor + ":" + std::to_string(_puerto));
        return;
    }

    // 2. El Handshake inicial: pedimos nombre hasta recibir WELCOME.
    // Dado que aun no existe el hilo receptor, el hilo principal enviara HELLO y leera la respuesta
    // directamente sin competir por _socket o _buffer.
    while (true) {
        _consola.escribir("Tu nombre (una palabra):");
        std::string nombre;
        if (!std::getline(std::cin, nombre)) {
            return;
        }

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

    // 3. Despertamos el hilo receptor y pedimos la lista inicial de sesiones.
    // A partir de aqui separamos las responsabilidades: el hilo receptor leera del socket y
    // el hilo principal leera de teclado/envia ordenes.
    std::thread receptor(&ClienteCine::recibir, this);
    enviar(protocolo::SESSIONS);
    mostrarAyuda();

    // 4. El bucle principal de ordenes hasta "salir" o cierre de entrada.
    std::string linea;
    bool seguir = true;
    while (seguir && std::getline(std::cin, linea)) {
        std::vector<std::string> partes = protocolo::partir(linea);
        if (!partes.empty()) {
            seguir = tratarOrden(partes);
        }
    }
    // Si salimos con (Ctrl+Z / Ctrl+D) sin pasar por "salir", avisamos al servidor con QUIT.
    if (seguir) {
        enviar(protocolo::QUIT);
    }

    // Esperamos a que termine el hilo receptor (al recibir BYE o cerrarse el socket).
    // Si omitimos join() podriamos provocar std::terminate al destruirse std::thread.
    receptor.join();
}

bool ClienteCine::tratarOrden(const std::vector<std::string>& partes) {
    // Normalizacion de entrada: la orden en minusculas y los argumentos (sesiones/butacas)
    // en mayusculas (p. ej. "ver s1" -> "S1", "reservar f5" -> "F5").
    // Este metodo solo envia comandos al servidor; las respuestas y avisos los procesa
    // el hilo receptor en tratarMensaje().
    std::string orden = protocolo::minusculas(partes[0]);
    std::vector<std::string> argumentos;
    for (const std::string& p : protocolo::resto(partes, 1)) {
        argumentos.push_back(protocolo::mayusculas(p));
    }

    bool enviado = true;
    if (orden == ordenes::SESIONES && argumentos.empty()) {
        enviado = enviar(protocolo::SESSIONS);
    } 
    else if (orden == ordenes::VER && argumentos.size() == 1) {
        enviado = enviar(protocolo::unir({protocolo::MAP, argumentos[0]}));
    } 
    else if (orden == ordenes::RESERVAR || orden == ordenes::CANCELAR) {
        // Hacemos una comprobacion en capa de presentacion: exigimos una sesion activa y al menos una butaca
        // antes de gastar un viaje de red (las reglas de 1-4 butacas, rango y propiedad
        // las valida el servidor).
        std::string sesion = _estado.sesionActual();
        if (sesion.empty()) {
            _consola.escribir("Primero elige una sesion con " + ordenes::VER);
        } 
        else if (argumentos.empty()) {
            _consola.escribir("Indica al menos una butaca, por ejemplo: " + orden + " F5");
        } 
        else {
            std::string tipo = (orden == ordenes::RESERVAR) ? protocolo::RESERVE : protocolo::CANCEL;
            enviado = enviar(protocolo::unir({tipo, sesion, protocolo::unir(argumentos)}));
        }
    } else if (orden == ordenes::SALIR && argumentos.empty()) {
        enviar(protocolo::QUIT);
        return false;
    } 
    else {
        mostrarAyuda();
    }

    // Si falla el envio (debido a un socket roto o una caida del servidor), cortamos el bucle principal.
    if (!enviado) {
        _consola.escribir("Se ha perdido la conexion con el servidor");
        return false;
    }
    return true;
}

void ClienteCine::dibujar() {
    // Se ejecuta desde el hilo receptor cada vez que llega un cambio relevante
    // (MAP, OK, TAKEN o FREED). Pedimos una copia del mapa protegida por mutex
    // en _estado para no leer memoria compartida en carrera.
    std::string mapa = _estado.mapa();

    // Si aun no hay mapa cargado para la sesion activa, no dibujamos nada.
    if (mapa.empty()) {
        return;
    }

    // Pasamos copias (cabecera y mapa) a _consola para pintar el tablero completo
    // con las dimensiones fijas del protocolo (filas y columnas).
    _consola.dibujarMapa(_estado.cabecera(_estado.sesionActual()), mapa, protocolo::FILAS, protocolo::COLUMNAS);
}

void ClienteCine::tratarMensaje(const std::vector<std::string>& partes) {
    // Despachamos cada mensaje ya troceado del protocolo hacia la actualizacion de
    // _estado y/o la salida por _consola.
    // Se ejecuta siempre en el hilo receptor.
    const std::string& tipo = partes[0];

    if (tipo == protocolo::SESSION && partes.size() >= 4) {
        // Catalogo de sesiones: SESSION <id> <hora> <titulo con posibles espacios>.
        // Guardamos la cabecera formateada para tenerla lista cuando el usuario pida "ver".
        std::string titulo = protocolo::unir(protocolo::resto(partes, 3));
        _estado.guardarSesion(partes[1], partes[2] + " - " + titulo);
        _consola.escribir("  " + partes[1] + "  " + partes[2] + "  " + titulo);
    } 
    else if (tipo == protocolo::END) {
        // Marca de fin del listado de sesiones; no requiere actualizar estado ni consola.
    } 
    else if (tipo == protocolo::MAP && partes.size() == 3) {
        // Mapa completo de una sesion: reemplazamos el estado local y redibujamos.
        _estado.ponerMapa(partes[1], partes[2]);
        dibujar();
    } 
    else if (tipo == protocolo::OK && partes.size() >= 4) {
        // Confirmacion de operacion propia: OK RESERVE|CANCEL <sesion> <butacas...>.
        // Marcamos nuestras butacas como MIA (reservadas) o LIBRE (canceladas) y repintamos.
        std::vector<std::string> butacas = protocolo::resto(partes, 3);
        bool reserva = (partes[1] == protocolo::RESERVE);
        _consola.escribir((reserva ? "Reservadas: " : "Canceladas: ") + protocolo::unir(butacas));
        if (_estado.cambiarButacas(partes[2], butacas, reserva ? protocolo::MIA : protocolo::LIBRE)) {
            dibujar();
        }
    } 
    else if ((tipo == protocolo::TAKEN || tipo == protocolo::FREED) && partes.size() >= 3) {
        // Difusion en tiempo real de cambios hechos por otros clientes:
        // TAKEN <sesion> <butacas...> o FREED <sesion> <butacas...>.
        // Solo redibuja si el cambio afecta a la sesion que estamos viendo en _estado.
        std::vector<std::string> butacas = protocolo::resto(partes, 2);
        std::string simbolo = (tipo == protocolo::TAKEN) ? protocolo::OCUPADA : protocolo::LIBRE;
        if (_estado.cambiarButacas(partes[1], butacas, simbolo)) {
            dibujar();
        }
    } 
    else if (tipo == protocolo::ERR) {
        // Error de protocolo o de negocio traducido para la consola.
        _consola.escribir(explicarError(partes));
    } 
    else if (tipo == protocolo::BYE) {
        // Hacemos una confirmacion de cierre tras QUIT; recibir() usara esto para salir del bucle.
        _consola.escribir("Hasta pronto");
    } else {
        // Cualquier cosa fuera de formato o no reconocida queda registrada sin tumbar el hilo.
        _consola.escribir("Mensaje desconocido: " + protocolo::unir(partes));
    }
}

void ClienteCine::mostrarAyuda() {
    // Imprimimos en consola una referencia rapida de las ordenes disponibles en español,
    // usando las constantes de ordenes:: para evitar duplicados.
    _consola.escribir("Ordenes: " + ordenes::SESIONES + " | " + ordenes::VER + " S1 | " + ordenes::RESERVAR + " F5 F6 | " + ordenes::CANCELAR + " F5 | " + ordenes::SALIR);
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
        if (detalle.empty()) {
            return "Butacas incorrectas (" + reglas + ").";
        }
        return "Butaca incorrecta " + detalle + " (" + reglas + ").";
    }
    if (codigo == protocolo::NO_SESSION) {
        return "No existe la sesion " + detalle;
    }
    if (codigo == protocolo::NAME_TAKEN) {
        return "Ese nombre ya esta en uso. Elige otro.";
    }
    if (codigo == protocolo::NO_NAME) {
        return "Todavia no te has presentado con un nombre.";
    }
    if (codigo == protocolo::BAD_COMMAND) {
        return "El servidor no ha entendido el mensaje.";
    }
    return "Error del servidor: " + protocolo::unir(partes);
}
