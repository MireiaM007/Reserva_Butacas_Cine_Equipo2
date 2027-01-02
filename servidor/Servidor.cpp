#include "Servidor.h"

#include <cctype>
#include <exception>
#include <iostream>
#include <thread>

#include "Protocolo.h"

constexpr std::size_t MAX_NOMBRE = 32;              // Limite maximo de caracteres para el apodo del cliente.
constexpr std::size_t MAX_BUTACAS_POR_PETICION = 4; // Tope de butacas por RESERVE o CANCEL para acotar peticiones.

// Comprobamos que el nombre de usuario no esta vacio, entra dentro del limite 
// y no contiene espacios y/o caracteres que rompan el framing por linea.
bool nombreValido(const std::string& nombre) {
    if (nombre.empty() || nombre.size() > MAX_NOMBRE) {
        return false;
    }
    for (unsigned char c : nombre) {
        if (std::isspace(c) || std::iscntrl(c)) {
            return false;
        }
    }
    return true;
}

// Referencia rapida de uso del modulo Protocolo:
// - Parsear entrada:   auto partes = protocolo::partir(linea);  -> partes[0] == protocolo::RESERVE.
// - Serializar salida: protocolo::unir({protocolo::OK, protocolo::RESERVE, sesion, ...}).
// - Extraer butacas:   protocolo::resto(partes, 2) en "RESERVE S1 F5 F6" -> {"F5", "F6"}.

Servidor::Servidor(unsigned short puerto, Cine& cine)
    : _aceptador(_contexto), _cine(cine) {
    // Configura el socket de escucha TCP sobre IPv4 y abre el puerto en estado de escucha.
    asio::ip::tcp::endpoint direccion(asio::ip::tcp::v4(), puerto);
    _aceptador.open(direccion.protocol());
#ifndef _WIN32
    // En sistemas POSIX permite reutilizar el puerto tras reiniciar sin esperar TIME_WAIT;
    // en Windows se omite para evitar que dos instancias escuchen a la vez en el mismo puerto.
    _aceptador.set_option(asio::ip::tcp::acceptor::reuse_address(true));
#endif
    _aceptador.bind(direccion);
    _aceptador.listen();
}

void Servidor::ejecutar() {
    // Bucle principal de aceptacion: el hilo principal solo se encarga de admitir conexiones entrantes para no bloquear nuevos clientes.
    while (true) {
        // Socket temporal asociado al io_context del servidor para recibir al proximo cliente.
        asio::ip::tcp::socket socket(_contexto);
        // Usamos un error_code en vez de excepciones por si aparece un posible fallo de red
        // (por ejemplo, un cliente que aborta antes de completar el accept) no muera el proceso.
        asio::error_code error;

        // Bloqueamos hasta que un cliente haya completado el handshake TCP sobre _aceptador.
        _aceptador.accept(socket, error);
        if (error) {
            // Registramos el fallo de forma sincronizada y vuelve a esperar la siguiente conexion.
            mostrar("Error en accept: " + error.message());
            continue;
        }

        // Lanzamos un hilo dedicado por cliente:
        // - &Servidor::atender + this llama al metodo miembro sobre esta instancia.
        // - std::move(socket) transfiere la propiedad exclusiva del descriptor sin copiarlo.
        // - detach() desacopla el ciclo de vida del hilo porque no guardamos un contenedor
        //   de threads ni hay mecanismo de apagado ordenado con join() en este diseño.
        std::thread(&Servidor::atender, this, std::move(socket)).detach();
    }
}

void Servidor::mostrar(const std::string& texto) {
    // Protegemos std::cout con RAII para que las trazas de hilos concurrentes no se entrelacen.
    std::lock_guard<std::mutex> lk(_mutexConsola);
    std::cout << texto << '\n';
}

void Servidor::atender(asio::ip::tcp::socket socket) {
    // La conexion vive exclusivamente en este hilo; en _clientes solo guardamos su puntero mientras siga activo.
    Conexion conexion(std::move(socket));
    std::string quien = conexion.descripcion();
    std::string nombre; // Se quedara vacio mientras el cliente no haya completado el HELLO inicial.
    mostrar("Conectado " + quien);

    // Capturamos las excepciones del hilo para aislar el fallo a esta sesion y que no se apague el servidor.
    try {
        while (true) {
            std::string linea;
            bool demasiadoLarga = false;
            if (!conexion.leerLinea(linea, demasiadoLarga)) {
                if (!demasiadoLarga) break; // desconexion sin QUIT o error de lectura irrecuperable
                // Si se supera MAX_LINEA sin el delimitador '\n', notificamos error pero mantenemos el bucle.
                if (!conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}))) break;
                continue;
            }

            std::vector<std::string> partes = protocolo::partir(linea);
            std::string error = protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND});
            if (partes.empty()) {
                if (!conexion.enviar(error)) break;
                continue;
            }
            const std::string& orden = partes[0];

            // QUIT es valido tanto antes como despues de HELLO, pero no admitimos parametros extra.
            if (orden == protocolo::QUIT) {
                if (partes.size() > 1) {
                    if (!conexion.enviar(error)) break;
                    continue;
                }
                if (!conexion.enviar(protocolo::BYE)) {
                    mostrar("Aviso: fallo al enviar BYE a " + quien);
                }
                break;
            }

            bool seguir = true;
            if (orden == protocolo::HELLO) {
                // Solo aceptamos un HELLO por conexion, con una unica particion valida como nombre.
                if (partes.size() != 2 || !nombre.empty() || !nombreValido(partes[1])) {
                    seguir = conexion.enviar(error);
                } else if (!_clientes.anadir(partes[1], conexion)) {
                    // Comprobacion en ListaClientes para evitar nombres o apodos duplicados.
                    seguir = conexion.enviar(protocolo::unir(
                        {protocolo::ERR, protocolo::NAME_TAKEN, partes[1]}));
                } else {
                    nombre = partes[1];
                    mostrar(quien + " es " + nombre);
                    seguir = conexion.enviar(protocolo::unir({protocolo::WELCOME, nombre}));
                }
            } else if (nombre.empty()) {
                // Antes de identificarse, las ordenes del dominio devuelven NO_NAME; lo desconocido, BAD_COMMAND.
                bool conocida = orden == protocolo::SESSIONS || orden == protocolo::MAP ||
                                orden == protocolo::RESERVE || orden == protocolo::CANCEL;
                if (conocida) error = protocolo::unir({protocolo::ERR, protocolo::NO_NAME});
                seguir = conexion.enviar(error);
            } else {
                seguir = tratarPeticion(conexion, nombre, partes);
            }
            if (!seguir) break; // fallo al escribir en el socket: cerramos la sesion
        }
    } catch (const std::exception& e) {
        mostrar("Error con " + quien + ": " + e.what());
    }

    // Orden critico de destruccion: retiramos el puntero de _clientes ANTES de que salga del ambito
    // conexion, evitando punteros colgantes. Las reservas del usuario se conservan en Cine.
    if (!nombre.empty()) _clientes.quitar(nombre);
    mostrar("Desconectado " + quien + " " + nombre);
}

bool Servidor::tratarPeticion(Conexion& conexion, const std::string& nombre,
                              const std::vector<std::string>& partes) {
    if (partes.empty()) {
        return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
    }
    const std::string& orden = partes[0];

    // SESSIONS: envia el catalogo completo (una linea SESSION por sesion) y cierra con END.
    if (orden == protocolo::SESSIONS && partes.size() == 1) {
        for (const DatosSesion& s : _cine.sesiones()) {
            if (!conexion.enviar(protocolo::unir({protocolo::SESSION, s.id, s.hora, s.titulo}))) {
                return false;
            }
        }
        return conexion.enviar(protocolo::END);
    }

    // MAP: consulta el estado actual de una sesion; si falla, traduce el Motivo con textoError.
    if (orden == protocolo::MAP && partes.size() == 2) {
        std::string mapa;
        Resultado r = _cine.mapa(partes[1], nombre, mapa);
        if (!r.correcto) return conexion.enviar(textoError(r, partes[1]));
        return conexion.enviar(protocolo::unir({protocolo::MAP, partes[1], mapa}));
    }

    // RESERVE y CANCEL comparten formato ("ORDEN sesion butaca1 [butaca2...]") y semantica atomica.
    bool reserva = (orden == protocolo::RESERVE);
    if ((reserva || orden == protocolo::CANCEL) && partes.size() >= 3) {
        const std::string& sesion = partes[1];
        std::vector<std::string> butacas = protocolo::resto(partes, 2);
        if (butacas.empty() || butacas.size() > MAX_BUTACAS_POR_PETICION) {
            return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
        }

        // Al regresar de Cine su mutex ya esta liberado, evitando E/S de red bajo seccion critica.
        Resultado r = reserva ? _cine.reservar(sesion, butacas, nombre)
                              : _cine.cancelar(sesion, butacas, nombre);
        if (!r.correcto) return conexion.enviar(textoError(r, sesion));

        std::string lista = protocolo::unir(butacas);
        bool enviado = conexion.enviar(protocolo::unir({protocolo::OK, orden, sesion, lista}));
        // Difundimos TAKEN/FREED aunque falle el OK directo porque el estado en Cine ya quedo persistido;
        // ListaClientes mantiene el orden fijo de cerrojos (_mutex -> _mutexEnvio).
        std::string aviso = reserva ? protocolo::TAKEN : protocolo::FREED;
        _clientes.difundir(protocolo::unir({aviso, sesion, lista}), nombre);
        return enviado;
    }

    return conexion.enviar(protocolo::unir({protocolo::ERR, protocolo::BAD_COMMAND}));
}

// ---- YA HECHO -------------------------------------------------------------

// Traducimos el enum interno Motivo de Cine al formato textual de error del protocolo.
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
