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
* cliente/ClienteCine.cpp - Comentar y corregir
* cliente/EstadoCliente.cpp - Corregir
* servidor/Cine.cpp - Código y comentarios
* servidor/Conexion.cpp - Código y comentarios
* servidor/ListaClientes.cpp - Código y comentarios
* servidor/Servidor.cpp - Completar código y comentar
* registro-ia.md - Documentar los prompts de ia utilizados
* memoria.md - Actualizar la sesión de hoy

## 2. Prueba de la carrera

Esto es lo que aparece en la terminal 2 al ejecutar prueba_carrera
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
Esto es lo que aparece en la terminal 1 al ejecutar a la vez:
```
Datos en: C:/Users/mirei/Documents/1.Butacas_Cine/Reserva_Butacas_Cine_Equipo2/bd
Servidor escuchando en el puerto 5555
Conectado: 127.0.0.1:59943
Conectado: 127.0.0.1:59945
Conectado: 127.0.0.1:59946
Conectado: 127.0.0.1:59947
Identificado: Prueba3 (127.0.0.1:59943)
Conectado: 127.0.0.1:59948
Conectado: 127.0.0.1:59959
Identificado: Prueba2 (127.0.0.1:59945)
Conectado: 127.0.0.1:59951
Conectado: 127.0.0.1:59952
Identificado: Prueba1 (127.0.0.1:59946)
Conectado: 127.0.0.1:59953
Conectado: 127.0.0.1:59954
Conectado: 127.0.0.1:59955
Identificado: Prueba5 (127.0.0.1:59947)
Conectado: 127.0.0.1:59956
Identificado: Prueba13 (127.0.0.1:59956)
Conectado: 127.0.0.1:59958
Conectado: 127.0.0.1:59950
Identificado: Prueba7 (127.0.0.1:59950)
Conectado: 127.0.0.1:59961
Conectado: 127.0.0.1:59960
Identificado: Prueba16 (127.0.0.1:59959)
Conectado: 127.0.0.1:59962
Conectado: 127.0.0.1:59963
Conectado: 127.0.0.1:59944
Identificado: Prueba8 (127.0.0.1:59951)
Identificado: Prueba9 (127.0.0.1:59952)
Identificado: Prueba11 (127.0.0.1:59953)
Identificado: Prueba10 (127.0.0.1:59954)
Identificado: Prueba12 (127.0.0.1:59955)
Conectado: 127.0.0.1:59957
Identificado: Prueba15 (127.0.0.1:59958)
Identificado: Prueba6 (127.0.0.1:59948)
Identificado: Prueba18 (127.0.0.1:59961)
Identificado: Prueba17 (127.0.0.1:59960)
Identificado: Prueba19 (127.0.0.1:59962)
Identificado: Prueba20 (127.0.0.1:59963)
Identificado: Prueba4 (127.0.0.1:59944)
Identificado: Prueba14 (127.0.0.1:59957)
Desconectado: Prueba7 (127.0.0.1:59950)
Desconectado: Prueba3 (127.0.0.1:59943)
Desconectado: Prueba20 (127.0.0.1:59963)
Desconectado: Prueba1 (127.0.0.1:59946)
Desconectado: Prueba16 (127.0.0.1:59959)
Desconectado: Prueba9 (127.0.0.1:59952)
Desconectado: Prueba13 (127.0.0.1:59956)
Desconectado: Prueba2 (127.0.0.1:59945)
Desconectado: Prueba19 (127.0.0.1:59962)
Desconectado: Prueba11 (127.0.0.1:59953)
Desconectado: Prueba4 (127.0.0.1:59944)
Desconectado: Prueba15 (127.0.0.1:59958)
Desconectado: Prueba8 (127.0.0.1:59951)
Desconectado: Prueba18 (127.0.0.1:59961)
Desconectado: Prueba12 (127.0.0.1:59955)
Desconectado: Prueba10 (127.0.0.1:59954)
Desconectado: Prueba6 (127.0.0.1:59948)
Desconectado: Prueba17 (127.0.0.1:59960)
Desconectado: Prueba14 (127.0.0.1:59957)
Desconectado: Prueba5 (127.0.0.1:59947)
```

Por que solo un cliente consigue la butaca:
Cine::reservar mantiene el mutex mientras comprueba, marca y guarda. El primer hilo ocupa A1 y los otros 19 la encuentran ocupada.

## 3. Por que los avisos se envian despues de soltar el mutex de Cine
Enviar por red puede bloquearse, y con el mutex cogido pararía todas las reservas. Además, así no se tienen a la vez el mutex de Cine y los de la lista y las conexiones.

