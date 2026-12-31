//Trae la declaración de la clase y sus atributos: _mutex, _sesion, _mapa y _sesiones
#include "EstadoCliente.h"
//Trae constantes y funciones comunes, ejemplo FILAS, COLUMNAS, indiceButaca, ...
#include "Protocolo.h"

// Esta función apunta cómo es una sesión que nos ha dicho el servidor.
// Por ejemplo: sesion = "S1" y descripcion = "18:00 - Pelicula 1".
void EstadoCliente::guardarSesion(const std::string& sesion, const std::string& descripcion) {
    // Cojo el candado que protege la lista de sesiones. La llave se suelta sola
    // al terminar la función, aunque salgamos antes de tiempo con un return.
    // Mientras la tengo, el otro hilo no puede leer ni cambiar esta lista.
    std::lock_guard<std::mutex> lk(_mutex);
    // En la agenda de sesiones (nombre -> descripción) pongo esta sesión.
    // Si ya existía, se sustituye por lo nuevo; si no, se crea en ese momento.
    _sesiones[sesion] = descripcion;
}  // Aquí se suelta la llave automáticamente.

// Esta función prepara el texto de arriba del mapa: la cabecera que se ve en pantalla.
// Recibe el nombre de una sesión, por ejemplo "S1".
std::string EstadoCliente::cabecera(const std::string& sesion) {
    // Cojo el candado porque vamos a buscar en la agenda que también usa el otro hilo.
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    auto it = _sesiones.find(sesion);     //.find busca pero no crea la clave si no existe. auto deja que el compilador deduzca el tipo
    if (it == _sesiones.end()) { //.end() : no encontrado, se devolverá el identificador
        return "Sesion " + sesion; //Devuelve ejemplo: Sesion S1
    }
    return "Sesion " + sesion + " - " + it->second; //it->second : calor del diccionario (horario y título de película). Devuelve ejemplo: Sesion S1 - 18:00 - Película 1
} //Se abre automáticamente

// Esta función solo dice qué sesión está mirando la persona en este momento.
// Si aún no ha escrito "ver S1", por ejemplo, devuelve un texto vacío ("").
std::string EstadoCliente::sesionActual() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre se detruye directamente y mutex se abre desprotegiendo.
    //Sección Crítica (SC)
    return _sesion; //Te enseña la string de la sesion actual
} //Se abre automáticamente

// Esta función se llama cuando el servidor manda el mapa de una sesión.
// Aparte de guardar los 80 simbolitos, apunta esa sesión como la que estamos viendo.
void EstadoCliente::ponerMapa(const std::string& sesion, const std::string& mapa) {
    // Un mapa que no tenga 80 caracteres (8 FILAS * 10 COLUMNAS) haria que dibujarMapa leyera fuera del string.
    if (mapa.size() != (std::size_t)(protocolo::FILAS * protocolo::COLUMNAS)) { //(std::size_t) : convierte el 80 al mismo tipoq ue size()
        return; //Devuelve None
    }
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    //sesion y mapa se cambian juntos para que alguien no vea la sesión de uno con el mapa de otro
    _sesion = sesion; 
    _mapa = mapa;
} //Se abre automáticamente

bool EstadoCliente::cambiarButacas(const std::string& sesion, const std::vector<std::string>& butacas, const std::string& simbolo) {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex);
    //Sección Crítica (SC)
    //Si el aviso es de otra sesión o no hay mapa, no se hace anda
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

// Esta función entrega una copia del mapa actual para poder dibujarlo.
std::string EstadoCliente::mapa() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre SC desprotegida
    //Sección Crítica (SC)
    return _mapa;
} //Se abre automáticamente
