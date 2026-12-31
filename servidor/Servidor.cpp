#include "Servidor.h"

#include <exception>
#include <iostream>
#include <thread>
#include <utility>

#include "Protocolo.h"


Servidor::Servidor(unsigned short puerto, Cine& cine)
    : _aceptador(_contexto), _cine(cine) {
    // Abro el recibidor para usar direcciones IPv4, que es el tipo normal de dirección
    // como 127.0.0.1. "v4" es simplemente la versión 4 de las direcciones de internet.
    _aceptador.open(asio::ip::tcp::v4());
    // Pido que se pueda volver a usar el puerto aunque el servidor se acabe de cerrar.
    _aceptador.set_option(asio::ip::tcp::acceptor::reuse_address(true));
    // Le digo en qué dirección y puerto tiene que esperar clientes.
    _aceptador.bind(asio::ip::tcp::endpoint(asio::ip::tcp::v4(), puerto));
    // Empiezo a escuchar.
    _aceptador.listen(asio::socket_base::max_listen_connections);
}


void Servidor::ejecutar() {
    while (true) {
        asio::error_code error;
        asio::ip::tcp::socket socket(_contexto);
        _aceptador.accept(socket, error);
        // Me quedo esperando hasta que llegue un cliente y se conecte.

        // Si ha habido algún error al aceptar...
        if (error) {
            // Si el error es que han cancelado la espera (operation_aborted) salimos del bucle.
            if (error == asio::error::operation_aborted) break;
            // Si es otro error (por ejemplo, falta de recursos temporal), lo cuento en la consola
            mostrar("Error al aceptar un cliente: " + error.message());
            continue;
        }

        // Hemos aceptado un cliente.
        try {
            std::thread(&Servidor::atender, this, std::move(socket)).detach();
        // Si crear el hilo falla,lo recojo con catch para que el servidor no se muera. Escribo el problema y sigo
        } catch (const std::exception& e) {
            mostrar(std::string("No se pudo atender al cliente: ") + e.what());
        }
    }
} 

void Servidor::mostrar(const std::string& texto) {
    std::lock_guard<std::mutex> lk(_mutexConsola);
    std::cout << texto << std::endl;
}

void Servidor::atender(asio::ip::tcp::socket socket) {
    Conexion conexion(std::move(socket));
    // Pido una descripción del cliente para los mensajes de la consola, algo como "IP:puerto".
    const std::string descripcion = conexion.descripcion();
    // Escribo en la consola que ha entrado un cliente.
    mostrar("Cliente conectado: " + descripcion);

    // Aquí apuntaré el nombre con el que se presenta el cliente.
    std::string nombre;
    // Esta variable dice si ya se ha presentado correctamente con HELLO. Empieza en false (no).
    bool identificado = false;

    while (true) {
        // Aquí guardaré la siguiente línea que mande el cliente, ya sin el salto de línea.
        std::string linea;
        // Esta variable dirá si la línea era demasiado larga
        bool demasiadoLarga = false;
        if (!conexion.leerLinea(linea, demasiadoLarga)) {
            // Si el motivo fue que era demasiado larga, respondo ERROR BAD_COMMAND.
            if (demasiadoLarga) {
                // Mando la respuesta de error.
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) {
                    break;
                }
                continue;
            }
            break;
        }

        std::vector<std::string> partes = protocolo::partir(linea);
        // Si la línea estaba vacía o solo tenía espacios, no hay orden que entender.
        if (partes.empty()) {
            // Respondo ERROR BAD_COMMAND. Si no se puede enviar, salgo del bucle.
            if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) {
                break;
            }
            // La conexión sigue viva; paso a leer la siguiente línea.
            continue;
        }

        // Si la primera palabra es QUIT, el cliente quiere despedirse.
        if (partes[0] == protocolo::QUIT) {
            // QUIT no lleva nada más detrás. Si le han puesto argumentos, está mal escrito.
            if (partes.size() != 1) {
                // Aviso con BAD_COMMAND. Si no se puede enviar, salgo del bucle.
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) {
                    break;
                }
                // No era un QUIT válido, así que seguimos atendiendo al cliente.
                continue;
            }
            conexion.enviar(protocolo::BYE);
            // Salgo del bucle. Abajo se quitará de la lista de clientes si estaba apuntado.
            break;
        }

        // Si la primera palabra es HELLO, el cliente se quiere presentar con un nombre.
        if (partes[0] == protocolo::HELLO) {
            // HELLO debe ser exactamente "HELLO nombre".
            if (identificado || partes.size() != 2) {
                // Respondo BAD_COMMAND. Si no se puede enviar, salgo del bucle.
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) {
                    break;
                }
                // Seguimos con la conversación normal.
                continue;
            }

            // Intento apuntar a este cliente con el nombre "partes[1]" en la lista de conectados.
            
            if (!_clientes.anadir(partes[1], conexion)) {
                // El nombre ya está en uso por otra persona. Respondo ERROR NAME_TAKEN
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::NAME_TAKEN}))) {
                    break;
                }
                // El cliente sigue conectado y puede probar con otro nombre.
                continue;
            }

            // El nombre era libre y ya está apuntado. Ahora le mando WELCOME con su nombre.
            if (!conexion.enviar(protocolo::unir({protocolo::WELCOME, partes[1]}))) {
                // Si no se pudo enviar la bienvenida, este cliente no se ha presentado de verdad.
                // Lo quito de la lista para no dejar su nombre ocupado sin motivo y salgo.
                _clientes.quitar(partes[1]);
                break;
            }

            // La bienvenida salió bien. Ahora sí guardo su nombre en la variable local y
            // marco "identificado" como verdadero para permitirle el resto de órdenes.
            nombre = partes[1];
            identificado = true;
            // Escribo en la consola del servidor que este cliente ya se ha presentado, con
            // su nombre y la dirección desde la que se conectó entre paréntesis.
            mostrar("Cliente identificado: " + nombre + " (" + descripcion + ")");
            // Se acabó el HELLO; pasamos a leer la siguiente petición.
            continue;
        }

        //Si el cliente no esta indentificado, le devolvemos NO_NAME.
        if (!identificado) {
            // Mando ERROR NO_NAME. Si falla el envío, salgo del bucle; si no, sigo leyendo.
            if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::NO_NAME}))) break;
            continue;
        }

        if (!tratarPeticion(conexion, nombre, partes)) break;
    }  // Fin del bucle de conversación con este cliente.

    // Hemos salido del bucle por QUIT o porque se cortó la conexión. Si el cliente llegó a
    // identificarse, lo quito de la lista para que su nombre vuelva a estar libre.
    if (identificado) _clientes.quitar(nombre);
    // Escribo en la consola que el cliente se ha ido, con su nombre y su dirección.
    // Si no llegó a presentarse, el nombre estará vacío, pero la dirección se ve igual.
    mostrar("Cliente desconectado: " + nombre + " (" + descripcion + ")");
}

bool Servidor::tratarPeticion(Conexion& conexion, const std::string& nombre,
                              const std::vector<std::string>& partes) {
    // Por si acaso llega una lista vacía (no debería, ya lo miró atender), respondemos
    // que la orden está mal y devolvemos si se pudo enviar.
    if (partes.empty()) {
        return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
    }

    const std::string& orden = partes[0];

    // ---------- ORDEN SESSIONS: pedir la lista de sesiones ----------
    if (orden == protocolo::SESSIONS) {
        // SESSIONS va sola, sin nada más. Si trae más palabras, está mal escrita.
        if (partes.size() != 1) {
            // Respondo ERROR BAD_COMMAND y devuelvo si se pudo enviar (true) o no (false).
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }
        // Pido a Cine una copia de la lista de sesiones.
        std::vector<DatosSesion> sesiones = _cine.sesiones();
        // Recorro una a una todas las sesiones para responder una línea por cada una.
        for (const DatosSesion& sesion : sesiones) {
            
            std::string respuesta =
                protocolo::unir({protocolo::SESSION, sesion.id, sesion.hora, sesion.titulo});
            // Mando la línea. Si falla el envío, devuelvo false para que se cierre la atención.
            if (!conexion.enviar(respuesta)) return false;
        }
        return conexion.enviar(protocolo::END);
    }

    // ---------- ORDEN MAP: pedir el mapa de una sesión ----------
    if (orden == protocolo::MAP) {
        // MAP tiene que ser exactamente "MAP sesion" (dos palabras). Si no, está mal escrita.
        if (partes.size() != 2) {
            // Respondo ERROR BAD_COMMAND y devuelvo el resultado del envío.
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }
        const std::string& sesion = partes[1];
        std::string mapa;
        Resultado r = _cine.mapa(sesion, nombre, mapa);
        // Si la ficha dice que no fue correcto, convierto el motivo en un texto de error con textoError y se lo mando al cliente. 
        if (!r.correcto) return conexion.enviar(textoError(r, sesion));
        // Si fue bien, monto "MAP sesion " seguido de los 80 símbolos y lo mando.
        return conexion.enviar(protocolo::unir({protocolo::MAP, sesion, mapa}));
    }

    // ---------- ÓRDENES RESERVE Y CANCEL: reservar o cancelar butacas ----------
    if (orden == protocolo::RESERVE || orden == protocolo::CANCEL) {
        //Tiene que ser 2 palabras o mas si o si.
        if (partes.size() < 2) {
            // Respondo ERROR BAD_COMMAND y devuelvo si se pudo enviar.
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }
        // La segunda palabra es la sesión. Los trozos desde la posición 2 hasta el final
        // son las butacas: en "RESERVE S1 F5 F6", resto(partes, 2) da {"F5", "F6"}.
        const std::string& sesion = partes[1];
        std::vector<std::string> butacas = protocolo::resto(partes, 2);
        // Apunto si esta orden es una reserva (true) o una cancelación (false). Con "? :"
        const bool esReserva = (orden == protocolo::RESERVE);


        Resultado r = esReserva ? _cine.reservar(sesion, butacas, nombre)
                                : _cine.cancelar(sesion, butacas, nombre);
        // Si Cine dice que no se pudo (sesión inexistente, butaca mal, ocupada, no es tuya...), convierto el motivo en "ERROR ..."
        if (!r.correcto) return conexion.enviar(textoError(r, sesion));

        // Si llegamos aquí, la reserva o cancelación se hizo correctamente y ya está guardada en el fichero.

        std::vector<std::string> respuesta = {protocolo::OK, orden, sesion};
        respuesta.insert(respuesta.end(), butacas.begin(), butacas.end());
        // Mando la confirmación al cliente y guardo en "contestado" si se pudo enviar.
        bool contestado = conexion.enviar(protocolo::unir(respuesta));


        std::vector<std::string> aviso = {esReserva ? protocolo::TAKEN : protocolo::FREED, sesion};
        aviso.insert(aviso.end(), butacas.begin(), butacas.end());

        _clientes.difundir(protocolo::unir(aviso), nombre);
        // Devuelvo si se pudo confirmar al autor. Si no, atender() cortará la conversación.
        return contestado;
    }

    // Si hemos llegado hasta aquí, la orden no es ninguna de las que entiende el servidor.
    // Respondo ERROR BAD_COMMAND y devuelvo si se pudo enviar.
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
