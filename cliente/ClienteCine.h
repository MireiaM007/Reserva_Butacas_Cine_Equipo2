#pragma once

#include <string>
#include <vector>

#include <asio.hpp>

#include "Consola.h"
#include "EstadoCliente.h"

// Cliente TCP de consola con una arquitectura de dos hilos:
// - Hilo principal (se encarga de ejecutar): conecta, hace el handshake HELLO, lee teclado y envia ordenes.
// - Hilo receptor (se encarga de recibir): lee lineas del servidor, actualiza _estado y redibuja el mapa.
class ClienteCine {
public:
    // Inicializamos host, puerto y el socket TCP asociado al io_context interno.
    ClienteCine(const std::string& servidor, unsigned short puerto);

    // Aqui podemos observar el ciclo completo del cliente: 
    // 1. Se conecta al servidor
    // 2. Pide el nombre hasta WELCOME
    // 3. Lanza el hilo receptor 
    // 4. Atiende ordenes hasta que se le indique "salir"/EOF
    // 5. Hace un join() antes de volver.
    void ejecutar();

private:
    // Aqui tenemos la rutina del hilo receptor: lee hasta BYE o desconexion y despacha cada mensaje.
    void recibir();

    // Interpreta un mensaje ya troceado del protocolo (SESSION, MAP, OK, TAKEN, FREED, ERR, BYE).
    void tratarMensaje(const std::vector<std::string>& partes);

    // Traduce una orden de consola (sesiones, ver, reservar, cancelar, salir) al protocolo
    // y la envia. Devuelve false al salir o si se pierde la conexion.
    bool tratarOrden(const std::vector<std::string>& partes);

    // Convierte un mensaje de error del protocolo a un mensaje legible para el usuario.
    std::string explicarError(const std::vector<std::string>& partes);

    // Envia una linea añadiendo el delimitador ('\n'). Que hemos diseñado para usarse solo desde el hilo principal.
    bool enviar(const std::string& texto);

    // Lee hasta FIN_LINEA usando _buffer y framing acotado; devuelve false si hay error o cierre.
    bool leerLinea(std::string& linea);

    // Solicita copias protegidas a _estado y repinta el mapa de butacas en _consola.
    void dibujar();

    // Imprime las ordenes disponibles usando las constantes de ordenes::.
    void mostrarAyuda();

    // Configuracion de conexion y contexto/socket de Asio (miembros privados con prefijo '_').
    std::string _servidor;
    unsigned short _puerto;
    asio::io_context _contexto;
    asio::ip::tcp::socket _socket;

    // Buffer residual de lectura TCP para conservar los bytes sobrantes entre las llamadas a leerLinea().
    std::string _buffer;

    // Encapsulan la impresion por consola y el estado local del mapa/sesion con sincronizacion.
    Consola _consola;
    EstadoCliente _estado;
};
