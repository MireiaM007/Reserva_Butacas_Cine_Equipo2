#include "ListaClientes.h"

bool ListaClientes::anadir(const std::string& nombre, Conexion& conexion) {
    std::lock_guard<std::mutex> cerrojo(_mutex);        // coge el mutex de la lista; se suelta solo al salir (RAII)
    if (_clientes.find(nombre) != _clientes.end()) {    // comprueba si ya hay un cliente conectado con ese nombre
        return false;                                   // nombre ocupado: no lo anade y devuelve false
    }
    _clientes[nombre] = &conexion;                      // guarda la direccion de la Conexion local del hilo (sin copiar)
    return true;                                        // comprobacion y alta hechas en un solo paso atomico (Req. 4)
}

void ListaClientes::quitar(const std::string& nombre) {
    std::lock_guard<std::mutex> cerrojo(_mutex);        // coge el mutex de la lista para modificar _clientes de forma segura
    _clientes.erase(nombre);                            // borra la entrada del cliente; si no estaba, no hace nada
}

void ListaClientes::difundir(const std::string& linea, const std::string& excepto) {
    // TODO: requisito de concurrencia 6 ("Nunca dos mutex del reves").
}
