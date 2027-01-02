# Memoria del trabajo: servidor de reserva de butacas

Equipo:

- Alejandro Ruiz Vélez
- Mireia Martínez Lloret
- Chengjun Linhuang
- Vicent David Brugal
- Natanaël Sela Mihoes

## 1. Registro de sesiones

| Fecha | Duración | Asistentes |
| :---: | :---: | :--- |
| 16/12/2026 | 40 min | Todo el equipo |

**Resumen de la sesión (16/12/2026):**
* Creamos el repositorio de GitHub.
* Subimos el `.zip` descomprimido del proyecto base dado por el profesor.
* Creamos las *branches*.
* Registramos el primer prompt en `registro-ia.md`.


| Fecha | Duración | Asistentes |
| :---: | :---: | :--- |
| 22/12/2026 | 1 hora | Mireia, Vicent y Natanaël |

**Resumen de la sesión (22/12/2026):**
* Añadimos en Conexion.cpp la función para leer líneas y enviarlas (bool Conexion::leerLinea, bool Conexion::enviar)


| Fecha | Duración | Asistentes |
| :---: | :---: | :--- |
| 31/12/2026 | 1:45 hora | Todo el equipo |

**Resumen de la sesión (31/12/2026):**

Comentamos y programamos los siguientes archivos:
* cliente/EstadoCliente.cpp - Código con todos los métodos completos y comentarios.
* servidor/Servidor.cpp - Código y comentarios.
* servidor/Cine.cpp - Código y comentarios.
* servidor/Conexion.cpp - Código y comentarios.
* cliente/ClienteCine.cpp - Código con todos los métodos completos y comentarios.
* cliente/ClienteCine.h - Comentarios para quitarnos dudas.
* servidor/ListaClientes.cpp - Código y comentarios.


| Fecha | Duración | Asistentes |
| :---: | :---: | :--- |
| 1/1/2027 | 2 horas | Todo el equipo |

**Resumen de la sesión (1/1/2027):**

Comentamos programamos y corregimos errores en los siguientes archivos:
* ...

## 2. Prueba de la carrera

```
PS C:\Users\mirei\Documents\1.Butacas_Cine\Reserva_Butacas_Cine_Equipo2> .\build\prueba_carrera\Debug\prueba_carrera.exe
Prueba5: OK RESERVE S1 A1
Prueba2: ERROR TAKEN A1
Prueba13: ERROR TAKEN A1
Prueba10: ERROR TAKEN A1
Prueba9: ERROR TAKEN A1
Prueba16: ERROR TAKEN A1
Prueba1: ERROR TAKEN A1
Prueba6: ERROR TAKEN A1
Prueba7: ERROR TAKEN A1
Prueba17: ERROR TAKEN A1
Prueba20: ERROR TAKEN A1
Prueba14: ERROR TAKEN A1
Prueba11: ERROR TAKEN A1
Prueba3: ERROR TAKEN A1
Prueba15: ERROR TAKEN A1
Prueba18: ERROR TAKEN A1
Prueba19: ERROR TAKEN A1
Prueba12: ERROR TAKEN A1
Prueba8: ERROR TAKEN A1
Prueba4: ERROR TAKEN A1
----------------------------------------
OK: 1 (debe ser 1)
ERROR TAKEN A1: 19 (debe ser 19)
Resultado: CORRECTO
```

Por que solo un cliente consigue la butaca:
Cine::reservar mantiene el mutex mientras comprueba, marca y guarda. El primer hilo ocupa A1 y los otros 19 la encuentran ocupada.

## 3. Por que los avisos se envian despues de soltar el mutex de Cine
Enviar por red puede bloquearse, y con el mutex cogido pararía todas las reservas. Además, así no se tienen a la vez el mutex de Cine y los de la lista y las conexiones.

