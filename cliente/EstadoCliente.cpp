//Trae la declaración de la clase y sus atributos: _mutex, _sesion, _mapa y _sesiones
#include "EstadoCliente.h"
//Trae constantes y funciones comunes, ejemplo FILAS, COLUMNAS, indiceButaca, ...
#include "Protocolo.h"

void EstadoCliente::guardarSesion(const std::string& sesion, const std::string& descripcion) { //const std::string& recibe el texto sin copiarlo ni modificarlo
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Si no tuviese nombre C++ lo destruiría en la misma línea y el mutex se abriría al instante.
    //Sección Crítica (SC)
    _sesiones[sesion] = descripcion; //Diccionario de strings con key la sesión "S1" y value el horario y película "18:00 - Pelicula 1"
} //Se abre automáticamente

std::string EstadoCliente::cabecera(const std::string& sesion) {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    auto it = _sesiones.find(sesion);     //.find busca pero no crea la clave si no existe. auto deja que el compilador deduzca el tipo
    if (it == _sesiones.end()) { //.end() : no encontrado, se devolverá el identificador
        return "Sesion " + sesion; //Devuelve ejemplo: Sesion S1
    }
    return "Sesion " + sesion + " - " + it->second; //it->second : valor del diccionario (horario y título de película). Devuelve ejemplo: Sesion S1 - 18:00 - Película 1
} //Se abre automáticamente

std::string EstadoCliente::sesionActual() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre se destruye directamente y mutex se abre desprotegiendo.
    //Sección Crítica (SC)
    return _sesion; //Te enseña la string de la sesion actual
} //Se abre automáticamente

void EstadoCliente::ponerMapa(const std::string& sesion, const std::string& mapa) {
    // Un mapa que no tenga 80 caracteres (8 FILAS * 10 COLUMNAS) haria que dibujarMapa leyera fuera del string.
    if (mapa.size() != (std::size_t)(protocolo::FILAS * protocolo::COLUMNAS)) { //(std::size_t) : convierte el 80 al mismo tipo que size()
        return; //Sale sin cambiar nada
    }
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    //sesion y mapa se cambian juntos para que alguien no vea la sesión de uno con el mapa de otro
    _sesion = sesion; 
    _mapa = mapa;
} //Se abre automáticamente

bool EstadoCliente::cambiarButacas(const std::string& sesion, const std::vector<std::string>& butacas, const std::string& simbolo) {
    // Evita acceder a simbolo[0] si llegase un simbolo vacio
    if (simbolo.empty()) {
        return false;
    }
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    //Si el aviso es de otra sesión o no hay mapa, no se hace nada
    if (sesion != _sesion || _mapa.empty()) {
        return false;
    }
    //Enseña si se ha tocado algo
    bool cambiado = false;
    //El búcle for recorre las butacas
    for (const std::string& b : butacas) {
        int i = protocolo::indiceButaca(b);   // La butaca "A1" se convierte a índice 0, así hasta "H10" que será índice 79. -1 si está mal
        if (i == -1) {
            continue; //Si una butaca está mal escrita, pasa a la siguiente
        }
        _mapa[i] = simbolo[0]; //simbolo es un string de 1 caracter
        cambiado = true; //true hay que redibujar
    }
    return cambiado;
} //Se abre automáticamente

std::string EstadoCliente::mapa() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre SC desprotegida
    //Sección Crítica (SC)
    return _mapa;
} //Se abre automáticamente
