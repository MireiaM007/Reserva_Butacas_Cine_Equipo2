#include "EstadoCliente.h"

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
    // Pido el candado porque la sesión actual la puede cambiar el hilo que recibe mensajes.
    std::lock_guard<std::mutex> lk(_mutex);
    // Devuelvo una copia del nombre de la sesión actual. Al ser una copia, el hilo
    // que la recibe puede usarla tranquilo aunque aquí se cambie justo después.
    return _sesion;
}

// Esta función se llama cuando el servidor manda el mapa de una sesión.
// Aparte de guardar los 80 simbolitos, apunta esa sesión como la que estamos viendo.
void EstadoCliente::ponerMapa(const std::string& sesion, const std::string& mapa) {
    // Cojo el candado porque voy a cambiar dos datos que también usa el otro hilo.
    std::lock_guard<std::mutex> lk(_mutex);
    // Apunto que desde ahora la sesión que estamos mirando es esta.
    _sesion = sesion;
    // Y guardo una copia del mapa tal cual me lo ha dado el servidor.
    _mapa = mapa;
}  // Se suelta el candado; los dos cambios han quedado hechos como una sola cosa.

// Esta función cambia unos simbolitos concretos del mapa, por ejemplo para poner una "X"
// cuando alguien reserva una butaca o una "M" cuando la reservo yo.
// Devuelve true si de verdad ha cambiado algo y false si no; así quien la llama sabe
// si merece la pena volver a dibujar el mapa en pantalla.
bool EstadoCliente::cambiarButacas(const std::string& sesion,
                                   const std::vector<std::string>& butacas,
                                   const std::string& simbolo) {
    // Cojo el candado porque voy a leer y escribir el mapa y la sesión actual.
    std::lock_guard<std::mutex> lk(_mutex);
    // Primero dos comprobaciones sencillas:
    // 1) Si el mensaje es de otra sesión que no estamos mirando, no toca este mapa.
    // 2) Si el símbolo no es exactamente un carácter (por ejemplo "X"), no sé qué poner.
    // Si falla cualquiera de las dos, devuelvo false y no cambio nada.
    if (sesion != _sesion || simbolo.size() != 1) return false;

    // Empiezo pensando que todavía no he cambiado nada.
    // Si más adelante cambio al menos una butaca, lo paso a true.
    bool cambiado = false;
    // Recorro una por una todas las butacas que me han dicho. "butaca" es cada nombre,
    // como "F5"; el bucle se repite con todas las que vengan en la lista.
    for (const std::string& butaca : butacas) {
        // Convierto el nombre de la butaca ("F5") en su número de sitio dentro del mapa.
        // Por ejemplo A1 es el sitio 0, A2 el 1... y si el nombre está mal, devuelve -1.
        int indice = protocolo::indiceButaca(butaca);
        // Si el nombre no vale (-1) o el número se sale del mapa que tenemos guardado,
        // me salto esa butaca y sigo con la siguiente. Así un mensaje raro no rompe nada.
        // El static_cast solo sirve para comparar dos números del mismo estilo y que el
        // programa no se queje al traducir el código; no cambia el valor de la posición.
        if (indice < 0 || static_cast<std::size_t>(indice) >= _mapa.size()) continue;
        // Miro qué hay ahora mismo en ese sitio del mapa. "simbolo[0]" es el único carácter
        // del símbolo, por ejemplo la 'X'. Si ya está puesto, no hay nada que hacer.
        if (_mapa[indice] != simbolo[0]) {
            // Si era otro símbolo, lo cambio por el nuevo. Estoy tocando el mapa guardado.
            _mapa[indice] = simbolo[0];
            // Apunto que sí ha habido un cambio para avisar más tarde con true.
            cambiado = true;
        }
    }
    // Devuelvo si al menos una casilla ha cambiado de verdad.
    return cambiado;
}  // Se suelta el candado; los cambios ya están guardados.

// Esta función entrega una copia del mapa actual para poder dibujarlo.
std::string EstadoCliente::mapa() {
    // Pido el candado porque el otro hilo puede estar cambiando alguna casilla ahora mismo.
    std::lock_guard<std::mutex> lk(_mutex);
    // Devuelvo una copia. Si el otro hilo cambia el original después, esta copia no se entera,
    // que es justo lo que queremos para dibujar sin sorpresas a medias.
    return _mapa;
}  // Se suelta el candado.
