#include "Cine.h"

#include "Protocolo.h"


// Constructor: carga en memoria lo que hay en los ficheros.
// No coge el mutex porque todavia no hay otros hilos usando el objeto.
Cine::Cine(AlmacenFicheros& almacen) : _almacen(almacen) {
    // Una Sala por cada sesion del fichero.
    for (const DatosSesion& s : _almacen.cargarSesiones()) {
        _salas.push_back(Sala(s.id, s.hora, s.titulo));
    }
    // Se ocupan las butacas que ya estaban reservadas.
    for (const DatosReserva& r : _almacen.cargarReservas()) {
        int i = buscar(r.sesion);
        // Se ignoran las lineas con una sesion o una butaca que no existen.
        if (i != -1 && _salas[i].butacaValida(r.butaca)) {
            _salas[i].ocupar(r.butaca, r.nombre);
        }
    }
}

// Devuelve la posicion de la sesion en salas porque es lo más sencillo, o -1 si no existe.
int Cine::buscar(const std::string& sesion) const {
    for (int i = 0; i < (int)_salas.size(); ++i) {
        if (_salas[i].id() == sesion) {
            return i;
        }
    }
    return -1;
}

// Reescribe el fichero con las reservas de todas las salas.
// Quien la llama ya tiene cogido el mutex.
// Si se cogiera de nuevo, deadlock porque mutex no es recursivo.
void Cine::guardar() {
    std::vector<DatosReserva> todas;
    for (const Sala& sala : _salas) {
        for (const DatosReserva& r : sala.reservas()) {
            todas.push_back(r);
        }
    }
    _almacen.guardarReservas(todas);
}

// Devuelve una copia de los datos de las sesiones (para SESSIONS).
std::vector<DatosSesion> Cine::sesiones() {
    std::lock_guard<std::mutex> cerrojo(_mutex);
    std::vector<DatosSesion> lista;
    for (const Sala& sala : _salas) {
        lista.push_back(DatosSesion{sala.id(), sala.hora(), sala.titulo()});
    }
    return lista;
}

// Deja en "mapa" los 80 caracteres de la sesion vistos por "nombre".
Resultado Cine::mapa(const std::string& sesion, const std::string& nombre, std::string& mapa) {
    std::lock_guard<std::mutex> cerrojo(_mutex);
    // Se protege la lectura: otro hilo podria estar reservando.
    int i = buscar(sesion);
    if (i != -1) {
        mapa = _salas[i].mapaPara(nombre);
        return Resultado{true, Motivo::Ninguno, ""};
    }
    // Aqui solo se llega si la sesion no existe.
    return Resultado{false, Motivo::SinSesion, ""};
}


// Reserva de 1 a 4 butacas. Todo o nada.
Resultado Cine::reservar(const std::string& sesion, const std::vector<std::string>& butacas,
                         const std::string& nombre) {
    // El mutex se mantiene desde que se comprueba hasta que se guarda.
    std::lock_guard<std::mutex> cerrojo(_mutex);
    int i = buscar(sesion);
    if (i != -1) {
        // Numero de butacas permitido: entre 1 y MAX_BUTACAS.
        if (butacas.empty() || butacas.size() > protocolo::MAX_BUTACAS) {
            return Resultado{false, Motivo::ButacaMal, ""};
        }
        // Primero se comprueban TODAS...
        // Todas las butacas deben existir en la sala.
        for (const std::string& b : butacas) {
            if (!_salas[i].butacaValida(b)) {
                return Resultado{false, Motivo::ButacaMal, b};
            }
        }
        for (const std::string& b : butacas) {
            if (!_salas[i].estaLibre(b)) {
                return Resultado{false, Motivo::Ocupada, b};
            }
        }
        // ...y solo entonces se reservan (todo o nada).
        for (const std::string& b : butacas) {
            _salas[i].ocupar(b, nombre);
        }
        // Se guarda antes de soltar el mutex.
        guardar();
        return Resultado{true, Motivo::Ninguno, ""};
    }
    // Aqui solo se llega si la sesion no existe.
    return Resultado{false, Motivo::SinSesion, ""};
}


// Cancela de 1 a 4 butacas propias. Todo o nada.
Resultado Cine::cancelar(const std::string& sesion, const std::vector<std::string>& butacas,
                         const std::string& nombre) {
    std::lock_guard<std::mutex> cerrojo(_mutex);
    int i = buscar(sesion);
    if (i != -1) {
        // Numero de butacas permitido: entre 1 y MAX_BUTACAS.
        if (butacas.empty() || butacas.size() > protocolo::MAX_BUTACAS) {
            return Resultado{false, Motivo::ButacaMal, ""};
        }
        // Todas las butacas deben existir en la sala.
        for (const std::string& b : butacas) {
            if (!_salas[i].butacaValida(b)) {
                return Resultado{false, Motivo::ButacaMal, b};
            }
        }
        for (const std::string& b : butacas) {
            // Una butaca libre tiene titular "", asi que tampoco es suya.
            if (_salas[i].titular(b) != nombre) {
                return Resultado{false, Motivo::NoEsTuya, b};
            }
        }
        // Todas son suyas: ahora si se liberan.
        for (const std::string& b : butacas) {
            _salas[i].liberar(b);
        }
        // Se guarda antes de soltar el mutex.
        guardar();
        return Resultado{true, Motivo::Ninguno, ""};
    }
    // Aqui solo se llega si la sesion no existe.
    return Resultado{false, Motivo::SinSesion, ""};
}
