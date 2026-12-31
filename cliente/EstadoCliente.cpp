#include "EstadoCliente.h"

#include "Protocolo.h"

void EstadoCliente::guardarSesion(const std::string& sesion, const std::string& descripcion) {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Si no tuviese C++ lo destruiría en la misma línea y el mutex se abriría al instante.
    //Sección Crítica (SC)
    _sesiones[sesion] = descripcion; //Diccionario de strings con key la sesión "S1" y value el horario y película "18:00 - Pelicula 1"
} //Se abre automáticamente

std::string EstadoCliente::cabecera(const std::string& sesion) {
    // TODO
    return "Sesion " + sesion;
}

std::string EstadoCliente::sesionActual() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre se detruye directamente y mutex se abre desprotegiendo.
    //Sección Crítica (SC)
    return _sesion; //Te enseña la string de la sesion actual
} //Se abre automáticamente

void EstadoCliente::ponerMapa(const std::string& sesion, const std::string& mapa) {
    // TODO
} 

bool EstadoCliente::cambiarButacas(const std::string& sesion,
                                   const std::vector<std::string>& butacas,
                                   const std::string& simbolo) {
    // TODO: la posicion de cada butaca en _mapa es protocolo::indiceButaca(butaca).
    return false;
}

std::string EstadoCliente::mapa() {
    // TODO
    return "";
}
