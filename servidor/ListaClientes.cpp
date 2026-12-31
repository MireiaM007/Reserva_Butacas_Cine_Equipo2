#include "ListaClientes.h"

// Esta función intenta apuntar a un cliente nuevo en la agenda con su nombre.
// Devuelve true si lo ha apuntado (el nombre estaba libre) o false si ya había alguien
// con ese mismo nombre. Comprobar y apuntar se hace todo con el candado cogido,
// así que dos clientes con el mismo nombre no pueden colarse a la vez.
bool ListaClientes::anadir(const std::string& nombre, Conexion& conexion) {
    // Cojo el candado de la agenda. La llave se suelta sola al terminar la función.
    // Mientras la tengo, ningún otro hilo puede ni buscar ni apuntar ni borrar clientes.
    std::lock_guard<std::mutex> lk(_mutex);
    // Busco el nombre en la agenda. find devuelve un "dedo" que señala la fila si existe.
    // Si el dedo NO ha llegado al final de la agenda, es que ya hay alguien con ese nombre.
    // En ese caso devuelvo false y no toco nada: el cliente tendrá que elegir otro nombre.
    if (_clientes.find(nombre) != _clientes.end()) return false;
    // El nombre está libre, así que creo la fila con ese nombre y guardo la dirección de
    // la conexión. El "&" significa "la dirección de": no quiero copiar el tubo entero,
    // solo apuntar dónde está. Esa conexión vivirá mientras su hilo de cliente esté activo
    // y, antes de destruirla, su hilo la quitará de aquí con quitar().
    _clientes[nombre] = &conexion;
    // Devuelvo true para avisar de que el cliente se ha apuntado correctamente.
    return true;
}  // Se suelta el candado de la agenda.

// Esta función quita de la agenda al cliente con ese nombre.
// Se llama cuando el cliente manda QUIT o cuando se corta la conexión de forma brusca.
void ListaClientes::quitar(const std::string& nombre) {
    // Cojo el candado porque estoy cambiando la agenda, que es compartida por todos.
    std::lock_guard<std::mutex> lk(_mutex);
    // "erase" borra la fila con ese nombre. Si el nombre ya no estaba, no pasa nada:
    // borrar algo que no existe simplemente deja la agenda igual y no da problemas.
    _clientes.erase(nombre);
}  // Se suelta el candado. El nombre queda libre para que otra persona pueda usarlo.

// Esta función manda una misma línea a todos los clientes apuntados en la agenda menos
// al que se llama "excepto". Por ejemplo, si Ana reserva una butaca, se manda el aviso
// TAKEN a todos menos a Ana, porque Ana ya se enteró con su propia respuesta OK.
void ListaClientes::difundir(const std::string& linea, const std::string& excepto) {
    // Cojo el candado de la agenda y lo mantengo MIENTRAS mando los avisos.
    // ¿Por qué? Porque así, mientras estoy usando las direcciones de las conexiones, el hilo
    // de un cliente que se esté desconectando no puede quitarlas y destruirlas a mitad de
    // mi envío. Se quedará esperando a que yo suelte el candado. Es un poco más lento,
    // pero así no tocamos conexiones que ya no existen.
    std::lock_guard<std::mutex> lk(_mutex);
    // Recorro la agenda fila por fila. Cada "cliente" tiene dos partes:
    // - cliente.first es el nombre (la primera columna de la agenda).
    // - cliente.second es la dirección donde está la Conexion (la segunda columna).
    // El "&" evita copiar la fila; solo miro la que ya está en la agenda.
    for (const auto& cliente : _clientes) {
        // Si el nombre de esta fila no es el excluido, le mando la línea a su conexión.
        // "->" sirve para llamar a una función yendo a la dirección guardada. Voy al tubo
        // que está apuntado en cliente.second y le pido que envíe la línea. Cada envío cogerá su
        // propio candado de escritura, pero siempre DESPUÉS del candado de esta agenda.
        // Ese orden (primero agenda, después tubo) es el mismo en todos los sitios para
        // que dos hilos no se queden esperándose uno al otro dando vueltas.
        if (cliente.first != excepto) cliente.second->enviar(linea);
    }
}  // Se suelta el candado de la agenda después de haber mandado todos los avisos.
