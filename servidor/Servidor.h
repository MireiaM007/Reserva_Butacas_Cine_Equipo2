#pragma once

#include <mutex>
#include <string>
#include <vector>

#include <asio.hpp>

#include "Cine.h"
#include "Conexion.h"
#include "ListaClientes.h"

// Servidor TCP concurrente que sigue el modelo de "un hilo por cliente" (Tema 11).
// Coordina la aceptacion de sockets en ejecutar(), gestiona el ciclo de vida y
// el protocolo de cada sesion en atender()/tratarPeticion() y delega el estado
// de salas/butacas a Cine manteniendo el orden de cerrojos con ListaClientes.
class Servidor {
public:
    // Abre y escucha el acceptor TCP IPv4 en el puerto indicado sobre la instancia de Cine.
    Servidor(unsigned short puerto, Cine& cine);

    // Bucle principal de accept(): se bloquea esperando clientes y lanza un hilo detached por conexion.
    void ejecutar();

private:
    // Punto de entrada del hilo dedicado a un cliente; posee la Conexion local y la retira
    // de _clientes antes de destruirla al salir (por QUIT, corte o excepcion).
    void atender(asio::ip::tcp::socket socket);

    // Procesa comandos ya verificados con HELLO (SESSIONS, MAP, RESERVE, CANCEL).
    // "partes" contiene las "particiones" devueltas por protocolo::partir.
    // Devuelve false si falla la escritura en el socket y hay que cerrar la sesion.
    bool tratarPeticion(Conexion& conexion, const std::string& nombre,
                        const std::vector<std::string>& partes);

    // Traduce un Resultado fallido de Cine (Motivo) a una linea de error del protocolo
    // (en el codigo actual usa el prefijo protocolo::ERR, p. ej. "ERR <codigo> [detalle]").
    std::string textoError(const Resultado& r, const std::string& sesion);

    // Escribe una linea en std::cout de forma segura entre hilos mediante RAII (_mutexConsola).
    void mostrar(const std::string& texto);

    asio::io_context _contexto;            // Contexto de E/S de Asio compartido por el acceptor y sockets.
    asio::ip::tcp::acceptor _aceptador;    // Socket pasivo que escucha y acepta conexiones entrantes.
    Cine& _cine;                           // Referencia al modelo de dominio y persistencia (no propietaria).
    ListaClientes _clientes;               // Registro thread-safe de clientes activos para difundir avisos.
    std::mutex _mutexConsola;              // Serializa el acceso a stdout desde los hilos de clientes.
};
