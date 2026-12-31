#include "Cine.h"

#include "Protocolo.h"

// Constructor: se ejecuta una sola vez, al arrancar el servidor. Prepara las salas con las
// sesiones guardadas y vuelve a ocupar las butacas que ya estaban reservadas en el disco.
// "_almacen(almacen)" apunta al almacén que nos pasan: no hacemos una copia, usamos el
// mismo almacén de toda la vida para leer y guardar los ficheros.
Cine::Cine(AlmacenFicheros& almacen) : _almacen(almacen) {
    // Pido al almacén la lista de sesiones que hay en sesiones.txt y las recorro una a una.
    // "const DatosSesion&" es una forma de mirar cada sesión sin copiarla ni cambiarla.
    for (const DatosSesion& sesion : _almacen.cargarSesiones()) {
        // Por cada sesión creo una Sala nueva con su identificador ("S1"), su hora ("18:00")
        // y su título ("Pelicula 1"). "push_back" la añade al final de la lista de salas.
        // Al crear la sala, todas sus butacas empiezan libres; ahora lo siguiente las ocupará.
        _salas.push_back(Sala(sesion.id, sesion.hora, sesion.titulo));
    }

    // Ahora leo las reservas guardadas en reservas.txt para recuperar el estado anterior.
    // Así, si el servidor se reinicia, las butacas que ya estaban vendidas siguen vendidas.
    for (const DatosReserva& reserva : _almacen.cargarReservas()) {
        // Busco en qué posición de la lista de salas está la sesión de esta reserva.
        // "buscar" devuelve un número de posición (0, 1, 2...) o -1 si no existe.
        int posicion = buscar(reserva.sesion);
        // Si la reserva apunta a una sesión que no existe, me la salto y sigo con la siguiente.
        // "continue" salta directamente a la próxima vuelta del bucle.
        if (posicion == -1) continue;
        // El "&" me deja trabajar con la sala encontrada de la lista, que es la original
        // y no una copia. Así, cuando la ocupo, la dejo ocupada de verdad en el cine.
        Sala& sala = _salas[posicion];
        // Antes de ocupar la butaca, compruebo que su nombre sea válido (de A1 a H10).
        // Así una línea rara del fichero no puede hacer que el programa acceda a un sitio que no toca.
        if (sala.butacaValida(reserva.butaca)) {
            // Ocupo la butaca con el nombre de la persona que la tenía reservada.
            // A partir de aquí, esa butaca aparece como ocupada en el mapa.
            sala.ocupar(reserva.butaca, reserva.nombre);
        }
    }
}  // Fin del constructor: las salas ya están listas y con las reservas antiguas puestas.

// Esta función busca una sesión por su nombre (por ejemplo "S2") dentro de la lista de salas.
// Devuelve su posición (0, 1, 2...) o -1 si no la encuentra. Es "const" porque solo mira,
// no cambia nada. No coge el candado aquí dentro: lo tienen que coger las funciones que
// la llaman antes de usarla, porque ya están tocando la lista de salas.
int Cine::buscar(const std::string& sesion) const {
    // Recorro las salas desde la primera (posición 0) hasta la última. "std::size_t" es
    // un número entero positivo que se usa para contar posiciones. El bucle suma 1 cada vuelta.
    for (std::size_t i = 0; i < _salas.size(); ++i) {
        // Si la sala de esta posición tiene el mismo identificador que me piden, esta es.
        // Comparo textos con "==". Devuelvo la posición convertida a int con static_cast,
        // que solo sirve para que el tipo de número encaje; el valor es el mismo.
        if (_salas[i].id() == sesion) return static_cast<int>(i);
    }
    // He mirado todas y ninguna coincide. Devuelvo -1 para decir "no está".
    return -1;
}  // Fin de buscar.

// Esta función junta todas las reservas que hay ahora mismo en las salas y las manda
// al almacén para que reescriba reservas.txt. No devuelve nada porque quien la llama no
// necesita una respuesta; el almacén se encarga de guardar lo mejor que pueda.
// MUY IMPORTANTE: se le llama siempre con el candado de Cine ya cogido, dentro de reservar()
// o cancelar(), para que nadie cambie una butaca mientras estamos haciendo la foto del fichero.
void Cine::guardar() {
    // Creo una lista vacía donde iré metiendo las reservas de todas las salas.
    std::vector<DatosReserva> reservas;
    // Recorro una a una todas las salas. Las miro sin copiarlas ni cambiarlas ("const Sala&").
    for (const Sala& sala : _salas) {
        // Le pido a esta sala la lista de sus butacas ocupadas. Cada una viene con su sesión,
        // su butaca y el nombre de su dueño. La guardo en una lista temporal.
        std::vector<DatosReserva> deSala = sala.reservas();
        // Meto todas las reservas de esta sala al final de la lista general. "insert" añade
        // el trozo que va desde el principio (begin) al final (end) de la lista de la sala.
        reservas.insert(reservas.end(), deSala.begin(), deSala.end());
    }
    // Ya tengo en una sola lista todas las reservas de todas las sesiones. Le pido al almacén
    // que reescriba reservas.txt con ellas. El almacén solo guarda textos; las reglas del
    // cine ya las hemos aplicado nosotros antes de llegar aquí.
    _almacen.guardarReservas(reservas);
}  // Fin de guardar.

// Esta función devuelve una lista con los datos de todas las sesiones para responder a SESSIONS.
std::vector<DatosSesion> Cine::sesiones() {
    // Cojo el candado de Cine porque voy a leer la lista de salas, que otros hilos pueden cambiar.
    std::lock_guard<std::mutex> lk(_mutex);
    // Creo la lista vacía donde iré poniendo una copia de los datos de cada sesión.
    std::vector<DatosSesion> resultado;
    // Recorro todas las salas sin modificarlas.
    for (const Sala& sala : _salas) {
        // Copio el identificador, la hora y el título de esta sala a una ficha nueva.
        // Las llaves {} sirven para construir la ficha con esos tres datos en ese orden.
        // "push_back" la añade al final de la lista que voy a devolver.
        resultado.push_back(DatosSesion{sala.id(), sala.hora(), sala.titulo()});
    }
    // Devuelvo la lista de copias. Al ser copias, se puede usar después de soltar el candado
    // sin miedo a que otro hilo esté cambiando las salas originales.
    return resultado;
}  // Aquí se suelta el candado.

// Esta función prepara el mapa de una sesión tal y como lo tiene que ver una persona concreta:
// libre si está vacía, "M" si la butaca es suya y "X" si es de otra persona.
// Recibe la sesión, el nombre de quien pregunta y "mapa" como caja donde dejar el resultado.
// Devuelve una ficha Resultado que dice si se pudo hacer o por qué no.
Resultado Cine::mapa(const std::string& sesion, const std::string& nombre, std::string& mapa) {
    // Cojo el candado de Cine para que nadie cambie butacas mientras preparo la foto del mapa.
    std::lock_guard<std::mutex> lk(_mutex);
    // Busco la posición de la sesión pedida en la lista de salas.
    int posicion = buscar(sesion);
    // Si no existe, devuelvo una ficha diciendo "incorrecto" y el motivo "SinSesion".
    // El tercer dato es la butaca que falla; aquí no hay ninguna, así que va vacío.
    if (posicion == -1) return Resultado{false, Motivo::SinSesion, ""};

    // La sesión existe. Le pido a su Sala que construya el mapa visto por "nombre":
    // pondrá punto en butacas libres, M en las de esta persona y X en las de los demás.
    // El resultado se guarda en la caja "mapa" que nos pasaron con "&".
    mapa = _salas[posicion].mapaPara(nombre);
    // Devuelvo una ficha diciendo que todo fue bien. "correcto" es true y el motivo es
    // "Ninguno" (no hay error). La butaca que falla va vacía porque no falló ninguna.
    return Resultado{true, Motivo::Ninguno, ""};
}  // Aquí se suelta el candado.

// Esta función intenta reservar una o varias butacas de una sesión para una persona.
// Las reglas son: entre 1 y 4 butacas, todas deben existir y estar libres, y todo o nada:
// si una falla, no se reserva ninguna. Devuelve una ficha con el resultado.
Resultado Cine::reservar(const std::string& sesion, const std::vector<std::string>& butacas,
                         const std::string& nombre) {
    // Cojo el candado de Cine y NO lo suelto hasta que termine toda la operación.
    // Esto es lo más importante para que no haya carreras: comprobar si están libres y
    // ocuparlas ocurre como una sola cosa que ningún otro hilo puede cortar por la mitad.
    std::lock_guard<std::mutex> lk(_mutex);
    // Busco la sesión en la lista de salas.
    int posicion = buscar(sesion);
    // Si la sesión no existe, devuelvo el resultado con el motivo SinSesion y salgo.
    if (posicion == -1) return Resultado{false, Motivo::SinSesion, ""};
    // Si no me han dado ninguna butaca o me han dado más de las permitidas (MAX_BUTACAS = 4),
    // devuelvo "ButacaMal" sin ninguna butaca concreta en el detalle. No reservo nada.
    if (butacas.empty() || butacas.size() > protocolo::MAX_BUTACAS) {
        return Resultado{false, Motivo::ButacaMal, ""};
    }

    // La sesión existe; el "&" me deja trabajar con su Sala original, no con una copia.
    Sala& sala = _salas[posicion];
    // Recorro las butacas pedidas por su posición en la lista. Las posiciones empiezan en 0:
    // butacas[0] es la primera, butacas[1] la segunda, etc. "i" es el número de la que toca.
    for (std::size_t i = 0; i < butacas.size(); ++i) {
        // Primero compruebo que esta butaca exista de verdad (de A1 a H10). Si no vale,
        // devuelvo ButacaMal con su nombre en el detalle para que el mensaje de error lo diga.
        if (!sala.butacaValida(butacas[i])) {
            return Resultado{false, Motivo::ButacaMal, butacas[i]};
        }
        // Después miro las butacas anteriores de esta misma petición para ver si esta ya
        // había salido repetida. "j" empieza en 0 y llega hasta justo antes que "i";
        // así comparo la actual con todas las que ya pasaron.
        for (std::size_t j = 0; j < i; ++j) {
            // Si alguna anterior es igual que la actual, la petición tiene una butaca repetida.
            // La trato como incorrecta y devuelvo su nombre en el detalle. No reservo nada.
            if (butacas[j] == butacas[i]) {
                return Resultado{false, Motivo::ButacaMal, butacas[i]};
            }
        }
    }

    // Ya sé que todas las butacas existen y que no están repetidas. Ahora compruebo que
    // estén TODAS libres antes de ocupar NINGUNA. Este primer recorrido solo mira y no toca.
    // Primero se comprueban todas; solo si todas están libres se ocupa alguna.
    for (const std::string& butaca : butacas) {
        // Pregunto a la sala si esta butaca está libre. Si no lo está (ya es de alguien),
        // devuelvo Ocupada con su nombre. Como todavía no he ocupado nada, la operación
        // entera se queda sin efecto: eso es lo que se llama "todo o nada".
        if (!sala.estaLibre(butaca)) {
            return Resultado{false, Motivo::Ocupada, butaca};
        }
    }
    // Todas estaban libres y ya tengo el candado cogido, así que ahora sí las ocupo una a una
    // con el nombre de esta persona. Nadie ajeno ha podido reservarlas entre medias porque
    // el candado no lo hemos soltado. Al terminar este bucle, todas son suyas.
    for (const std::string& butaca : butacas) sala.ocupar(butaca, nombre);

    // Guardo las reservas en el fichero. Lo hago estando todavía con el candado cogido,
    // para que la foto del fichero corresponda exactamente al estado que hemos dejado.
    guardar();
    // Devuelvo una ficha de éxito: correcto true, motivo Ninguno y sin butaca concreta.
    return Resultado{true, Motivo::Ninguno, ""};
}  // Aquí se suelta el candado de Cine. Ya se puede avisar a los demás clientes.

// Esta función intenta cancelar una o varias butacas de una sesión. Solo se pueden cancelar
// las butacas que están a nombre de la persona que lo pide, y también es todo o nada:
// si una no es suya, no se cancela ninguna de las pedidas.
Resultado Cine::cancelar(const std::string& sesion, const std::vector<std::string>& butacas,
                         const std::string& nombre) {
    // Cojo el candado de Cine y lo mantengo durante toda la operación, igual que en reservar.
    std::lock_guard<std::mutex> lk(_mutex);
    // Busco la sala de la sesión pedida.
    int posicion = buscar(sesion);
    // Si la sesión no existe, devuelvo SinSesion y no hago nada.
    if (posicion == -1) return Resultado{false, Motivo::SinSesion, ""};
    // Las mismas reglas de cantidad: hay que pedir entre 1 y 4 butacas. Si no, ButacaMal.
    if (butacas.empty() || butacas.size() > protocolo::MAX_BUTACAS) {
        return Resultado{false, Motivo::ButacaMal, ""};
    }

    // La sesión existe; el "&" me deja trabajar con su sala original, no con una copia.
    Sala& sala = _salas[posicion];
    // Recorro las butacas pedidas por su posición para comprobar que existan y no se repitan.
    // Esto se hace antes de tocar ninguna, para no dejar la operación a medias.
    for (std::size_t i = 0; i < butacas.size(); ++i) {
        // Si la butaca no existe o está mal escrita, devuelvo ButacaMal con su nombre.
        if (!sala.butacaValida(butacas[i])) {
            return Resultado{false, Motivo::ButacaMal, butacas[i]};
        }
        // Miro las butacas anteriores para detectar si esta está repetida en la misma petición.
        for (std::size_t j = 0; j < i; ++j) {
            // Si ya había salido igual, devuelvo ButacaMal con su nombre y no cancelo nada.
            if (butacas[j] == butacas[i]) {
                return Resultado{false, Motivo::ButacaMal, butacas[i]};
            }
        }
    }

    // Todas las butacas existen y no se repiten. Ahora compruebo que TODAS pertenezcan
    // a "nombre". Si una es de otra persona o está libre, no se cancela ninguna.
    // Solo se libera si todas las butacas pedidas pertenecen a "nombre".
    for (const std::string& butaca : butacas) {
        // Pregunto a la sala quién es el dueño actual de esta butaca. Si el dueño no es
        // exactamente "nombre" (puede ser otra persona o estar libre), devuelvo NoEsTuya.
        if (sala.titular(butaca) != nombre) {
            return Resultado{false, Motivo::NoEsTuya, butaca};
        }
    }
    // Todas eran suyas. Ahora sí las libero una a una: la sala vuelve a poner ""
    // como dueño, que significa que la butaca está libre otra vez.
    for (const std::string& butaca : butacas) sala.liberar(butaca);

    // Guardo el estado nuevo en el fichero sin soltar el candado, igual que al reservar.
    guardar();
    // Devuelvo que la cancelación se hizo correctamente y sin butaca problemática.
    return Resultado{true, Motivo::Ninguno, ""};
}  // Aquí se suelta el candado. Ahora el servidor puede avisar con FREED a los demás.
