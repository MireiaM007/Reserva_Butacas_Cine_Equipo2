# Cine TCP

Sistema de reserva de butacas con un servidor y varios clientes (C++ y Asio, sobre TCP). Trabajo en equipo de los Temas 10 a 13.

## Qué hay

- `protocolo/`: palabras del protocolo y funciones para pasar de texto a datos.
- `datos/`: capa de datos (biblioteca `datos`).
- `servidor/`: capa de lógica (ejecutable `servidor`).
- `cliente/`: capa de presentación (ejecutable `cliente`).
- `prueba_carrera/`: prueba de la condición de carrera (ejecutable `prueba_carrera`).
- `externo/asio/`: la biblioteca Asio (solo cabeceras).
- `bd/`: la "base de datos" del cine: `sesiones.txt` y, cuando se reserve algo, `reservas.txt`.
- `memoria.md`: memoria del trabajo.
- `registro-ia.md`: registro de uso de IA.

## Compilar

Hace falta CMake 3.16 o superior y un compilador con C++17.

Se puede abrir la carpeta del proyecto en Visual Studio (Archivo > Abrir > Carpeta) o en cualquier IDE con CMake. Desde la línea de comandos, en la carpeta raíz:

```
cmake -S . -B build
cmake --build build
```

## Ejecutar

En este orden, cada programa en su terminal:

1. Servidor: `servidor` (puerto 5555) o `servidor 6000`.
2. Uno o varios clientes: `cliente` (127.0.0.1:5555) o `cliente 192.168.1.20 6000`.
3. Prueba de concurrencia, con el servidor en marcha: `prueba_carrera` (20 hilos) o `prueba_carrera 200`.

Los ejecutables quedan dentro de `build/`, cada uno en su subcarpeta (por ejemplo, `build/servidor/servidor`). Con Visual Studio suele añadirse una carpeta `Debug` (por ejemplo, `build\servidor\Debug\servidor.exe`).

## Cómo funciona el servidor

- Atiende cada cliente en un hilo propio.
- Antes de cualquier petición hay que identificarse con `HELLO nombre` (si no, `ERROR NO_NAME`).
- No puede haber dos clientes conectados con el mismo nombre (`ERROR NAME_TAKEN`). El nombre queda libre al desconectarse.
- Una línea de más de 200 caracteres recibe `ERROR BAD_COMMAND` y se cierra la conexión.
- Si un cliente se desconecta sin `salir`, el servidor sigue funcionando y sus reservas se mantienen.
- Los avisos `TAKEN` y `FREED` se envían a los demás clientes identificados.

## Órdenes del cliente

Al arrancar, el cliente pide un nombre (una palabra que no esté en uso).

| Orden | Qué hace |
|---|---|
| `sesiones` | Muestra las sesiones |
| `ver S1` | Muestra el mapa de la sesión S1 |
| `reservar F5 F6` | Reserva butacas en la sesión que se está viendo |
| `cancelar F5` | Cancela butacas propias |
| `salir` | Cierra el cliente |

## Prueba de concurrencia

Con la butaca A1 de la sesión S1 libre, `prueba_carrera` debe dar 1 `OK` y 19 `ERROR TAKEN A1` (con 20 hilos).

## Dónde están los ficheros de datos

`sesiones.txt` y `reservas.txt` están en `bd/`. El servidor encuentra esa carpeta solo y al arrancar escribe `Datos en: ...` con la carpeta que usa.

Si no la encuentra, muestra las carpetas que ha probado. En ese caso, o para usar otra carpeta, se puede indicar con la variable de entorno `CINE_DATOS`.