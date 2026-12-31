//Trae la declaración de la clase y sus atributos: _mutex, _sesion, _mapa y _sesiones
#include "EstadoCliente.h"
//Trae constantes y funciones comunes, ejemplo FILAS o indiceButaca
#include "Protocolo.h"

void EstadoCliente::guardarSesion(const std::string& sesion, const std::string& descripcion) { //const std::string& recibe el texto sin copiarlo ni modificarlo
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Si no tuviese C++ lo destruiría en la misma línea y el mutex se abriría al instante.
    //Sección Crítica (SC)
    _sesiones[sesion] = descripcion; //Diccionario de strings con key la sesión "S1" y value el horario y película "18:00 - Pelicula 1"
} //Se abre automáticamente

std::string EstadoCliente::cabecera(const std::string& sesion) {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    auto it = _sesiones.find(sesion);     //.find busca pero no crea la clave si no existe. auto deja que el compilador deduzca el tipo
    if (it == _sesiones.end()) { //.end() : no encontrado, se devolverá el identificador
        return "Sesion " + sesion;
    }
    return "Sesion " + sesion + " - " + it->second; //it->second : calor del diccionario (horario y título de película)
} //Se abre automáticamente

std::string EstadoCliente::sesionActual() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre se detruye directamente y mutex se abre desprotegiendo.
    //Sección Crítica (SC)
    return _sesion; //Te enseña la string de la sesion actual
} //Se abre automáticamente

void EstadoCliente::ponerMapa(const std::string& sesion, const std::string& mapa) {
    // TODO
} 

bool EstadoCliente::cambiarButacas(const std::string& sesion, const std::vector<std::string>& butacas, const std::string& simbolo) {
    // TODO: la posicion de cada butaca en _mapa es protocolo::indiceButaca(butaca).
    return false;
}

std::string EstadoCliente::mapa() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre SC desprotegida
    //Sección Crítica (SC)
    return _mapa;
} //Se abre automáticamente
