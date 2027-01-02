# Registro de uso de IA

Este registro es obligatorio. Una entrada por cada prompt hecho a una IA (ChatGPT, Claude, Copilot Chat, Gemini...) y por cada sugerencia de autocompletado con IA del IDE que se acepte (Copilot, IntelliCode, el de CLion...), en el orden en que se hicieron. Si el equipo no ha usado ninguna IA, escribidlo aqui.

---

## Entrada 1

- **Fecha: 16-12-2026**
- **Persona: Mireia Martínez Lloret**
- **Herramienta: Gemini**
- **Por que se ha preguntado** (que problema o que duda habia): Estimar la cantidad de encuentros del grupo

- **Prompt** (copiado tal cual) o, si es autocompletado, **codigo sugerido** y que se ha cambiado de el: 

```
¿Cuál será la duración total de este proyecto y cuántas sesiones grupales de 2 o 3 horas serán necesarias? 
```

- **Que se ha usado de la respuesta y que se ha descartado, y por que: Se ha usado el reparto que ha dado para estimar un calendario de encuentros**

- **Como ha ayudado: Nos ha ayudado a estimar un calendario**

- **Que concepto se ha aprendido o aclarado: Nos ha aclarado el calendario para poder compaginarlo con las vacaciones**

---

## Entrada 2

- **Fecha: 31-12-2026**
- **Persona: Vicent David Burgal**
- **Herramienta: Claude**
- **Por que se ha preguntado** (que problema o que duda habia): Uso de vectores

- **Prompt** (copiado tal cual) o, si es autocompletado, **codigo sugerido** y que se ha cambiado de el: 

```
Por favor, ayúdame a recordar cómo se metían y sacaban elementos de un vector en c++  
```

- **Que se ha usado de la respuesta y que se ha descartado, y por que: Dado que era una consulta de contexto, no se ha implementado código dado**

- **Como ha ayudado: Me ha ayudado a poner el vector de DatosSesion**

- **Que concepto se ha aprendido o aclarado: Inserción y retirada de elementos en un vector**

---

## Entrada 3

- **Fecha: 1-1-2027**
- **Persona: Mireia Martínez Lloret**
- **Herramienta: Gemini**
- **Por que se ha preguntado** (que problema o que duda habia): Al abrir Protocolo.h salía subrayado rojo en #include <string> y no sabíamos si el código estaba roto.

- **Prompt** (copiado tal cual) o, si es autocompletado, **codigo sugerido** y que se ha cambiado de el:
```
Me sale C/C++(1696) cannot open source file "string" en VS Code, ¿es error de compilación o del editor?
```

- **Que se ha usado de la respuesta y que se ha descartado, y por que: Se usó la comprobación con CMake y la extensión de CMake Tools. Descartamos tocar los #include del proyecto base.**

- **Como ha ayudado: Nos tranquilizó al separar un fallo de IntelliSense de una compilación real con CMake.**

- **Que concepto se ha aprendido o aclarado: Que el editor marque un include no sustituye a comprobar si CMake compila sin errores.**
