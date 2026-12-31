#include "Conexion.h"

#include "Protocolo.h"

Conexion::Conexion(asio::ip::tcp::socket socket) : _socket(std::move(socket)) {
}

// Esta función lee UNA línea completa que haya mandado el cliente.
// - Si la consigue, la deja dentro de "linea" (sin el salto de línea) y devuelve true.
// - Si no puede leerla (conexión cerrada o error), devuelve false.
// - Si la línea es demasiado larga, además pone "demasiadoLarga" en true.
// "linea" y "demasiadoLarga" se pasan con "&" porque son como cajas que quien nos llama
// nos deja para que metamos ahí la respuesta; no son copias que se pierdan al terminar.
bool Conexion::leerLinea(std::string& linea, bool& demasiadoLarga) {
    // Al empezar damos por hecho que la línea no es demasiado larga. Solo lo cambiaremos
    // a true si descubrimos que no cabe en el límite.
    demasiadoLarga = false;
    // Vacío la caja de salida por si quien nos llama la reutiliza y le quedaban letras viejas.
    linea.clear();

    // Hoja para apuntar si algo falla al leer. Al empezar está vacía (sin error).
    asio::error_code error;
    // Pido leer hasta encontrar el salto de línea. Le paso:
    // 1) _socket: el canal del que leo.
    // 2) _buffer: la caja donde se van juntando las letras que llegan. Le digo que su
    //    tamaño máximo es MAX_LINEA (200). "dynamic_buffer" deja que la caja crezca sola
    //    hasta ese máximo según vayan llegando las letras.
    // 3) FIN_LINEA: el salto de línea que me dice que ya está completa la línea.
    // 4) error: aquí se apunta si algo va mal.
    // El resultado "leidos" es cuántos caracteres ha usado de la caja para esa línea.
    std::size_t leidos = asio::read_until(
        _socket, asio::dynamic_buffer(_buffer, protocolo::MAX_LINEA),
        protocolo::FIN_LINEA, error);

    // Si el error es "not_found" (no encontrado), significa que la caja se ha llenado
    // hasta los 200 caracteres y todavía no había salto de línea. O sea, la línea que
    // quiere mandar el cliente se pasa del máximo permitido.
    if (error == asio::error::not_found) {
        // Aviso a quien nos llama de que el motivo es que se pasó de larga.
        demasiadoLarga = true;
        // Tiro lo que había en la caja, porque no es una línea válida y no quiero mezclarlo
        // con lo que venga después.
        _buffer.clear();

        // La línea no cabe en el límite: se descarta el resto hasta el salto de línea.
        // ¿Por qué hago esto? Porque el cliente puede haber mandado más letras después
        // de las 200 que ya leí. Si no las saco del canal, cuando vuelva a leer creería
        // que son un mensaje nuevo y se confundiría. Voy leyendo de una en una hasta
        // tragarme el salto de línea final de esa línea gigante.
        while (true) {
            // Aquí guardaré cada letra que saque. Lo inicializo al carácter que representa
            // "nada" ('\0') para que la variable tenga algún valor desde el principio.
            char caracter = '\0';
            // Hoja de error solo para esta lectura pequeña.
            asio::error_code errorLectura;
            // Saco del canal un solo carácter y lo guardo en "caracter". El 1 dice cuántos
            // quiero. Si va bien, leidosResto será 1; si no, será 0 o habrá error.
            std::size_t leidosResto = _socket.read_some(asio::buffer(&caracter, 1), errorLectura);
            // Si hubo error o no se leyó nada, la conexión ya no sirve. Devuelvo false.
            if (errorLectura || leidosResto == 0) return false;
            // Si el carácter que acabo de sacar es el salto de línea, ya he terminado de
            // limpiar la línea gigante. Salgo del bucle con break.
            if (caracter == '\n') break;
        }
        // Devuelvo false porque no hay una línea válida que entregar. El servidor mirará
        // el valor de demasiadoLarga, verá que es true y responderá ERROR BAD_COMMAND.
        return false;
    }
    // Si hubo cualquier otro error (por ejemplo, el cliente cerró la conexión), ya no se
    // puede leer nada más de este canal. Limpio la caja y devuelvo false.
    if (error) {
        _buffer.clear();
        return false;
    }
    // Si no hubo error pero se leyeron 0 caracteres, tampoco hay línea que dar.
    // Es un caso raro de red, pero es mejor devolver false que entregar algo vacío.
    if (leidos == 0) return false;

    // Copio en la caja de salida "linea" los "leidos" caracteres del principio de _buffer.
    // assign(caja, desde, cuántos) coge ese trozo sin borrar todavía el original.
    linea.assign(_buffer, 0, leidos);
    // Ahora borro de la caja los caracteres que ya he usado. Si detrás había empezado a
    // llegar otra línea, se queda guardada en _buffer para la próxima vez.
    _buffer.erase(0, leidos);
    // Lo copiado incluye el salto de línea al final. Quien nos llama quiere el texto limpio,
    // así que quito ese último carácter. Compruebo antes que hay al menos uno para no borrar
    // de un texto vacío.
    if (linea.size() >= protocolo::FIN_LINEA.size()) {
        // Borro desde el final menos el tamaño del salto de línea hasta el final del texto.
        linea.erase(linea.size() - protocolo::FIN_LINEA.size());
    }
    // Ya tengo una línea limpia en la caja de salida; devuelvo true para indicar que salió bien.
    return true;
}  // Fin de leerLinea. La llave de la caja ya no se usa aquí, solo se han tocado textos.

// Esta función manda un texto al cliente por su canal. Devuelve true si salió bien
// y false si no se pudo enviar.
bool Conexion::enviar(const std::string& texto) {
    // Igual que en el cliente, todo mensaje del protocolo tiene que terminar en un salto
    // de línea. Se lo pego al texto para que el cliente sepa dónde acaba el mensaje.
    std::string mensaje = texto + protocolo::FIN_LINEA;
    // Cojo el candado de envío de ESTA conexión. ¿Por qué hace falta? Porque a un mismo
    // cliente le pueden estar escribiendo dos hilos a la vez: el suyo propio respondiendo
    // a una petición y otro hilo que manda un aviso de que alguien reservó una butaca.
    // Si los dos escribieran a la vez, los mensajes podrían mezclarse y salir un texto sin
    // sentido. La llave se suelta sola al terminar la función, aunque salgamos con return.
    std::lock_guard<std::mutex> lk(_mutexEnvio);
    // Hoja para apuntar si el envío falla.
    asio::error_code error;
    // Mando el mensaje completo por el canal. Con error_code no se para el programa de golpe:
    // si algo falla, queda apuntado en "error" y la función puede devolver false con tranquilidad.
    asio::write(_socket, asio::buffer(mensaje), error);
    // Si no hay error, devuelvo true. Si hay error, "!error" es false y avisamos de que no
    // se pudo enviar. Puede pasar, por ejemplo, si el cliente se desconectó a mitad.
    return !error;
}  // Aquí se suelta el candado de envío.

// Esta función sirve para saber desde dónde se conecta un cliente y poder escribirlo en
// la consola del servidor. Devuelve un texto como "127.0.0.1:54321" (IP y puerto).
std::string Conexion::descripcion() {
    // Hoja para apuntar si no se puede averiguar la dirección.
    asio::error_code error;
    // Pregunto al canal cuál es el "otro extremo", o sea, el ordenador y el puerto del
    // cliente que está al otro lado. Lo intento sin lanzar excepciones: si falla, lo apunta
    // en "error" y devuelve un extremo vacío que no usaremos.
    asio::ip::tcp::endpoint extremo = _socket.remote_endpoint(error);
    // Si hubo error (por ejemplo, la conexión ya se cerró), devuelvo "desconocido".
    if (error) return "desconocido";
    // Si fue bien, "extremo.address().to_string()" me da la IP como texto y "extremo.port()"
    // me da el número de puerto. Convierto el puerto a texto con std::to_string y los pego
    // con dos puntos en medio. Ese texto es el que devuelvo.
    return extremo.address().to_string() + ":" + std::to_string(extremo.port());
}  // Fin de descripcion.
