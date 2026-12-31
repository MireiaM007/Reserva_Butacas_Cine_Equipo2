//Trae la declaración de la clase y sus atributos: _mutex, _sesion, _mapa y _sesiones
#include "EstadoCliente.h"
//Trae constantes y funciones comunes, ejemplo FILAS o indiceButaca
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
    // Busco la sesión en la agenda. "it" es como un dedo que señala la fila encontrada.
    // "auto" deja que el programa averigüe solo el tipo de ese dedo, no hace falta escribirlo.
    auto it = _sesiones.find(sesion);
    // Si el dedo ha llegado al final de la agenda, es que esa sesión no está apuntada.
    // En ese caso devuelvo solo "Sesion S1" y ya está; no me invento la hora ni el título.
    if (it == _sesiones.end()) return "Sesion " + sesion;
    // Si sí está, monto "Sesion S1 - " y le pego la descripción que está guardada.
    // "it->second" significa "lo segundo de la fila que señala el dedo", o sea, la descripción.
    return "Sesion " + sesion + " - " + it->second;
}  // Se suelta el candado.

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
    // TODO
} 

bool EstadoCliente::cambiarButacas(const std::string& sesion, const std::vector<std::string>& butacas, const std::string& simbolo) {
    // TODO: la posicion de cada butaca en _mapa es protocolo::indiceButaca(butaca).
    return false;
}

// Esta función entrega una copia del mapa actual para poder dibujarlo.
std::string EstadoCliente::mapa() {
    //Cerrojo automático
    std::lock_guard<std::mutex> lk(_mutex); //El guardián se llama lk. Sin nombre SC desprotegida
    //Sección Crítica (SC)
    return _mapa;
} //Se abre automáticamente
