<!-- =============================================================================
EH3D-NODE-HMI-GUI
Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/EH3D_BANNER.svg" alt="EH3D-NODE-HMI-GUI banner" width="100%">
</p>

# 🖥️ EH3D-NODE-HMI-GUI

<p align="center"><a href="README.md">🇺🇸 English</a> | 🇪🇸 <b>Español</b> | <a href="README_fra.md">🇫🇷 Français</a> | <a href="README_ita.md">🇮🇹 Italiano</a> | <a href="README_deu.md">🇩🇪 Deutsch</a> | <a href="README_zho.md">🇨🇳 中文</a> | <a href="README_jpn.md">🇯🇵 日本語</a> | <a href="README_por.md">🇵🇹 Português</a></p>

### Una pantalla táctil de 10,1 pulgadas con un ESP32-P4 que controla por sí sola una máquina CNC, un láser o una máquina pick and place: las pantallas y el flujo de los programas de escritorio, en ocho idiomas, avisos y órdenes por voz, y una parada por hardware que no pasa por la pantalla.

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL%203.0--or--later-blue.svg" alt="GPL 3.0 or later">
  <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20ESP--IDF-00599C.svg" alt="C++17 and ESP-IDF">
  <img src="https://img.shields.io/badge/Languages-8-00E5FF.svg" alt="Languages">
  <img src="https://img.shields.io/badge/Version-0.2.6-0f6cbd.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-FFB020.svg" alt="Maturity">
</p>

---

**Comprobación de honestidad - lo que se ejecuta hoy:** las reglas de la pantalla están escritas en C++17 y probadas en un ordenador: el archivo de ajustes con sus valores seguros por defecto, la compuerta que debe pasar cada movimiento y cada orden de husillo (una confirmación en la pantalla, el pestillo de la parada por hardware, el enlace armado), las órdenes y avisos por voz en ocho idiomas, los textos de las pantallas, los diseños en vertical y en horizontal, los archivos de la microSD y el cliente de EH3D-SERVER (las peticiones, la lectura de la flota y el flujo de un trabajo desde un archivo de la tarjeta hasta su final). El firmware de ESP-IDF con las pantallas LVGL está escrito para el módulo Guition JC8012P4A1C y sus imágenes se compilan en GitHub Actions y se publican con cada versión, pero **no se ha grabado ni ejecutado en un módulo**; nunca ha hablado con un servidor real, y los movimientos de la propia máquina (movimiento manual, origen) van al servidor solo con el interruptor `jog_send` (apagado de serie); el enlace directo con el nodo todavía no está escrito.

---

> **Estado de seguridad (safety) y de seguridad informática:** esto no es un sistema de seguridad (safety). La parada que protege a las personas y a la máquina es un pulsador por hardware que corta el accionamiento por sí mismo, cableado aparte de esta pantalla; la pantalla solo lo lee, lo muestra y se niega a mover nada mientras está pulsado o sin reconocer. Un movimiento o una orden de husillo pide una confirmación en la pantalla, una orden por voz la pide siempre, y las órdenes por voz están desactivadas hasta que el operador las activa. No uses esta pantalla para manejar una máquina hasta que toda la cadena se haya probado en una real. El proyecto es independiente: no está hecho, avalado ni respaldado por Bungard Elektronik ni por Guition, y los nombres de producto aparecen solo para decir con qué máquinas y módulos está pensado para funcionar.

## 📋 De un vistazo

| | |
|---|---|
| Versión | `0.2.6` |
| Madurez | Andamiaje |
| Pruebas | 18 programas de prueba en el ordenador (381034 comprobaciones contadas) |
| Pila tecnológica | C++17, ESP-IDF 5.5, LVGL 9, ESP32-P4 |
| En hardware real | No: el firmware no se ha grabado ni ejecutado en un módulo y nada se ha conectado a una máquina |

**Ir a:** [Resumen](#-resumen) · [Arquitectura](#-arquitectura) · [Inicio rápido](#-inicio-rápido) · [Pruebas](#-pruebas) · [Estructura](#-estructura-del-repositorio) · [Relacionados](#-proyectos-relacionados)

## 🚦 Estado del proyecto

Cada línea es una parte de este repositorio y la luz dice hasta dónde llega hoy. Se escribe con lo que el repositorio puede demostrar (pruebas, compilaciones, ejecuciones), no con lo previsto.

🟢 Hecho y verificado · 🟡 Funciona, con límites conocidos · 🟠 Hecho a medias o sin verificar · 🔴 Sin hacer o sin funcionar

| Área | Estado | Qué significa aquí |
|---|---|---|
| Software | 🟠 | El proyecto ESP-IDF (ESP32-P4, LVGL 9, el archivo de ajustes en su propia partición) está escrito y las versiones publicadas llevan sus imágenes; ninguna se ha grabado en un módulo. |
| Pruebas | 🟡 | Pasan 18 programas de prueba en el ordenador (`ctest`): 381034 comprobaciones del archivo de ajustes, la compuerta, las órdenes y avisos por voz, los teclados, los avisos grabados, el cliente del servidor y los textos de las pantallas en ocho idiomas. |
| Reglas de seguridad | 🟡 | Todo movimiento y toda orden de husillo pasan por la compuerta: confirmación en la pantalla, pestillo de la parada por hardware que solo borra un reconocimiento en la pantalla cuando el pulsador está suelto, ningún movimiento con el enlace sin armar. Cubierto por pruebas; nunca probado con un pulsador de parada real. |
| Voz | 🟡 | Las órdenes y avisos por voz se reconocen y se formulan en ocho idiomas y se prueban como texto; no se ha usado ningún micrófono ni altavoz. |
| Pantallas | 🟠 | Las pantallas de máquina, trabajo (microSD), máquinas y estaciones y ajustes están escritas, en horizontal y en vertical, con el aspecto del programa de escritorio; la pestaña del visor sigue siendo una tarjeta vacía. Solo existe un dibujo del diseño, no una captura de un módulo. |
| Hardware real | 🔴 | Ningún módulo ha ejecutado este firmware, su cliente de EH3D-SERVER solo se ha probado en un ordenador y no se ha conectado nada a una máquina. |
| Documentación | 🟡 | README en ocho idiomas, la referencia de ajustes y las notas de hardware. |
| Servidor y tarjeta | 🟡 | Los archivos de la microSD (listado, nombres seguros, tipos), las peticiones a EH3D-SERVER, la lectura de la flota y el flujo de un trabajo (enviarlo listo, iniciarlo por la compuerta, seguirlo, responder al cambio de herramienta) se prueban en un ordenador con respuestas del servidor escritas a mano; los sockets y el controlador de la tarjeta nunca se han ejecutado en un módulo. |

## 🎯 Resumen

* La **compuerta**: todo movimiento y toda orden de husillo, venga de un toque o de la voz, pasa por un único lugar que decide ejecutarlo, pedir una confirmación o rechazarlo con un motivo; una parada siempre pasa.
* El **archivo de ajustes** `hmi.cfg`: todo valor afinado (idioma, brillo, el servidor, los interruptores de seguridad, la voz) es una línea de un archivo en su propia partición, nunca un número en el código; un valor fuera de rango se avisa y se queda el valor seguro por defecto.
* La **voz**: avisos hablados (trabajo terminado, cambio de herramienta, error, enlace perdido, parada por hardware) y una lista corta y fija de órdenes por voz en ocho idiomas; las órdenes que solo detienen se entienden dentro de una frase, las que mueven o giran deben decirse enteras y piden siempre una confirmación.
* Las **pantallas**: la máquina (movimiento manual, origen, husillo, inicio, parada), el trabajo, el visor, las máquinas y estaciones del servidor y los ajustes, en el orden y con los nombres del programa de escritorio; el botón de parada está siempre arriba.
* La **placa frente a la mesa** y el **final de un trabajo**: al elegir en la tarjeta un archivo de taladro o de ruta, el tamaño de su caja se compara con la mesa de la máquina (el recorrido que da el servidor menos el desplazamiento, o `table_width_mm` y `table_depth_mm` de `hmi.cfg`); una placa que no cabe ni tumbada ni girada se avisa en la página del trabajo con su tamaño y lo que se pasa, y el trabajo sigue permitido (el servidor rechaza lo que cae fuera de la mesa). Un trabajo cancelado o fallido se muestra como tal con el motivo del servidor, nunca se toma por terminado (no suena el aviso de fin) y se conserva para seguir desde los taladros ya hechos; lo que el servidor anota de un trabajo que pide más de lo que da el husillo se muestra al crearlo.
* El **módulo**: el Guition JC8012P4A1C (ESP32-P4 con 32 MB de RAM externa, pantalla táctil MIPI-DSI de 10,1 pulgadas y 800x1280, un ESP32-C6 para el Wi-Fi, el códec ES8311 con amplificador de altavoz y la entrada de micrófono ES7210). El panel de la unidad es el nuevo.
* **En vertical o en horizontal:** el ajuste `orientation` (`auto`, `landscape`, `portrait`) gira la imagen del panel: en horizontal (1280 x 800) el trabajo, la vista en planta y el pad de movimiento van en tres columnas sobre la barra de posición, en vertical (800 x 1280) se apilan; el toque cae donde se toca la pantalla en ambos.
* **La microSD y el servidor, como un solo flujo:** la tarjeta lista los archivos de taladrado y fresado; la pantalla envía el archivo elegido a EH3D-SERVER como un trabajo que espera listo, el operador lo inicia por la compuerta, y el progreso, las paradas por cambio de herramienta y el final vuelven desde la flota en tiempo real, igual que en los programas de escritorio y el nodo. La respuesta del servidor para cada trabajo se guarda en la tarjeta.
* **Las herramientas del archivo y el husillo:** al elegir un archivo la página del trabajo muestra lo que contiene (las herramientas, su diámetro y cuántos taladros o cortes tiene cada una) y una ficha por herramienta: un toque la desactiva o la activa, y el trabajo se envía al servidor sin ella (`skip_tools`); con todas desactivadas no se envía nada. También muestra el husillo que lleva la máquina (`original` o `vfd`) con sus revoluciones, según el servidor. Escrito y probado en un ordenador (`core/job_tools.hpp`); sin verlo en un módulo.
* **La compuerta respeta el husillo:** una orden de husillo lleva las vueltas que pide (`spindle_rpm`, lo que pide el botón del husillo) y la compuerta nunca la deja pasar de lo menor entre `spindle_max_rpm` y la velocidad máxima del husillo que lleva la máquina, según dice el servidor. Con `spindle_over = clip` (por defecto) una orden que pide más se recorta a esa velocidad y la pantalla lo avisa; con `refuse` se rechaza con un motivo. La confirmación muestra las vueltas que el husillo recibirá de verdad. Escrito y probado en el ordenador; sin ver en un módulo.
* **Un trabajo parado continúa:** cuando un trabajo sale de la máquina la pantalla pregunta al servidor cómo terminó; uno cancelado o fallido se muestra como parado, con los taladros (cortes) que hizo, y un botón envía de nuevo el mismo archivo con `skip` igual a los ya hechos, de modo que solo se taladra o fresa el resto. Las herramientas apagadas siguen apagadas y el inicio pasa por la compuerta como cualquier otro. Escrito y probado en el ordenador; sin ver en un módulo. Cuando el servidor responde a `resume-from` (guarda el pedido de cada trabajo), la pantalla le pide el trabajo nuevo en vez de reenviar el archivo, de modo que un trabajo continúa incluso tras reiniciar la pantalla y sin archivo; el trabajo nuevo solo queda listo, la página nombra el trabajo del que continúa y el operador lo inicia por la compuerta. A un servidor antiguo (sin esa ruta) se le responde como antes, con el archivo que guarda la pantalla.
* **Taladrar y después fresar:** un archivo de taladrado y uno de fresado elegidos uno tras otro son dos programas de un mismo trabajo: cuando el servidor dice que el taladrado terminó, se crea el fresado y espera a que el operario lo inicie, tras el cambio de herramienta, y la página del trabajo nombra el programa que viene después. Escrito y probado en el ordenador; sin ver en un módulo.

## 🧩 Papel en EH3D

EH3D-NODE-HMI-GUI es la pantalla propia del operador de una máquina CNC, un láser o una máquina pick and place (el mismo hardware que EH3D-NODE-BUNGARD-HMI): ocupa el lugar del PC junto a la máquina y es un cliente más de EH3D-SERVER, como EH3D-DRILLPRO, EH3D-ROUTEPRO y EH3D-BUNGARD-GUI. Un trabajo que la pantalla envía desde la microSD lo planifica el servidor y está en el mismo instante en los programas de escritorio; un trabajo iniciado desde un programa de escritorio muestra aquí su progreso; el servidor lo ejecuta en la máquina a través del nodo de la máquina. Los movimientos directos de la pantalla (movimiento manual, origen) usarán el mismo nodo, y ese enlace todavía no está escrito.

## 🏛️ Arquitectura

<p align="center">
  <img src="images/architecture.svg" alt="Arquitectura de EH3D-NODE-HMI-GUI: quién lo usa, qué contiene y de qué depende" width="100%">
</p>

Cómo encajan las partes de este repositorio: quién habla con él, qué contiene y de qué depende. El dibujo sale de `docs/architecture.json` y se comprueba contra el código.

## 🖼️ Capturas de pantalla

<p align="center">
  <img src="images/screenshots/screen-machine.png" alt="machine screen lying down" width="100%">
</p>

<p align="center"><em>La pantalla de la máquina en horizontal, en inglés: el trabajo, la vista en planta y el pad de movimiento en tres columnas, la posición y el botón de parada en la barra. Un dibujo del diseño hecho con los textos del firmware, no una captura de un módulo.</em></p>

<p align="center">
  <img src="images/screenshots/screen-portrait.png" alt="machine screen standing up" width="40%">
</p>

<p align="center"><em>La misma pantalla en vertical, en alemán: las tarjetas se apilan y la barra de posición queda abajo.</em></p>

<p align="center">
  <img src="images/screenshots/screen-card.png" alt="files of the microSD card" width="100%">
</p>

<p align="center"><em>La página de trabajo (aquí en italiano): los archivos de taladrado y fresado de la microSD, el elegido, y el botón que lo envía al servidor como un trabajo que espera listo.</em></p>

<p align="center">
  <img src="images/screenshots/screen-fleet.png" alt="machines and stations" width="100%">
</p>

<p align="center"><em>Máquinas y estaciones (aquí en portugués): todas las máquinas del servidor por estación, con su estado y el progreso de su trabajo, como las ven los programas de escritorio.</em></p>

<p align="center">
  <img src="images/screenshots/screen-confirm.png" alt="confirmation of a move" width="100%">
</p>

<p align="center"><em>Un movimiento pide una confirmación antes de que ocurra nada (aquí en español).</em></p>

<p align="center">
  <img src="images/screenshots/screen-stop.png" alt="hardware stop pressed" width="100%">
</p>

<p align="center"><em>La parada por hardware está pulsada: la pantalla lo dice, atenúa los botones que mueven y se niega a mover nada hasta que se reconozca la liberación (aquí en japonés).</em></p>

## ✨ Funciones

* **Una parada que no se puede olvidar:** el botón de parada está siempre arriba y siempre funciona; la parada por hardware se enclava y solo un reconocimiento en la pantalla, con el pulsador suelto, la borra.
* **La parada de un láser avisa cuando no ha llegado:** con `machine_kind = laser` el botón de parada envía la parada de emergencia del servidor para la máquina (`POST /work/machines/{id}/emergency-stop`, con trabajo o sin él) y conserva la cancelación del trabajo como respaldo para un servidor anterior a esa ruta; cuando la respuesta dice que la parada no llegó al controlador de la máquina (`controller.sent` es falso) queda una línea roja en la pantalla, en los ocho idiomas, hasta que una parada llegue, y la parada se vuelve a intentar. Escrito y probado en un ordenador; no visto en un módulo.
* **El paro de una CNC del plugin `cnc`:** esa máquina no tiene en el servidor el paro de máquina, así que el botón de paro envía su paro de emergencia (`POST /work/machines/{id}/emergency-stop`): el trabajo termina y la máquina queda enclavada hasta que un administrador la libere. Antes de la primera lectura de la flota la pantalla envía los dos paros.
* **La barra muestra dónde está una máquina CNC, solo lectura:** con `machine_kind = cnc` la pantalla lee `GET /work/machines/{id}/position` de `server_machine` con cada lectura de la flota y muestra la posición de trabajo X, Y, Z en mm. Por ahí no se mueve nada. Guiones, nunca un número viejo, cuando falta la respuesta, no está completa o los datos son viejos; a un servidor que se niega solo se le pregunta de vez en cuando. Escrito y probado en un ordenador; no visto en un módulo ni contra un servidor real.
* **Pausa, reanudar y cambio de herramienta:** el botón de pausa retiene el trabajo en el servidor (nunca lo cancela) y un botón lo deja seguir; en un cambio de herramienta, un botón lo responde una vez cambiada. Un trabajo de taladrado o fresado se para al final del agujero o trayectoria en curso y espera con el cabezal apartado; Reanudar lo deja seguir y, con el husillo parado, pregunta dos veces, cada una con su propia frase. El paro se envía con una tarea propia, al trabajo que el servidor muestra en la máquina (también uno lanzado desde el escritorio), con tres intentos y una espera corta, y al pulsar el paro por hardware también se envía; si no se puede enviar, la pantalla lo dice. Escrito y probado en un ordenador; el firmware nunca se ha ejecutado en un módulo.
* **Programas de G-code desde la tarjeta:** un archivo `.nc`, `.gcode` o `.tap` se envía a EH3D-SERVER como un trabajo de G-code propio (nunca emparejado con uno de taladrado o fresado) que queda listo; el operario lo inicia por el gate, puede pausarlo y reanudarlo (el servidor retiene los trabajos de G-code), y uno parado sigue por el servidor desde las líneas ya hechas. El servidor comprueba el programa contra la máquina y lo rechaza con su motivo en una máquina que no admite G-code. Escrito y probado en un ordenador; el firmware nunca se ha ejecutado en un módulo. Mientras un trabajo que sigue espera antes del primer movimiento, la pantalla avisa de que al dejarlo seguir la máquina vuelve al punto donde se paró y arranca el husillo que tenía el programa; cuando el servidor no continúa por sí solo, la pantalla muestra su motivo.
* **La barra del cambiador de herramientas (reglas y comprobaciones):** en una máquina cuyo modelo dice ATC, cada herramienta del trabajo recibe un hueco en la barra (del 1 al 14, las brocas pequeñas primero); el arranque se rechaza con una frase mientras una herramienta no tiene hueco, un hueco no está definido o dos herramientas comparten uno (`rack_check`); la petición del trabajo lleva los huecos y el encadenado del taladrado y el fresado (`request_version` 2, `rack_chain`; un servidor que la rechaza recibe el trabajo otra vez sin ellos); y un taladrado que termina con un fresado por venir es una etapa propia, con su aviso (`sound_stage`) y una línea que dice que sigue el fresado (`stage_window`), no el final del trabajo. La ventana para elegir los huecos a mano todavía no está en esta pantalla.
* **Confirmación antes de mover:** un movimiento o una orden de husillo muestra lo que hará y espera un toque, con tiempo límite; una petición nueva o un enlace perdido la descarta.
* **Ocho idiomas, también por voz:** inglés, español, italiano, alemán, francés, portugués de Portugal, chino y japonés en las pantallas, en los avisos hablados y en las órdenes por voz.
* **Seguro por defecto:** cada interruptor de seguridad tiene su ajuste y empieza en su posición conservadora: órdenes por voz desactivadas, confirmación por voz desactivada, confirmación activada, parada por hardware exigida.
* **El teclado adecuado para cada ajuste:** un número se escribe en un teclado numérico que conoce el rango y los decimales de ese ajuste (las flechas lo mueven una unidad, un valor fuera del rango no se acepta); un texto, como la dirección del servidor o el token, en un teclado completo con las teclas del idioma en uso (las diéresis, los acentos, la tilde, la cedilla), con una mayúscula de una letra y una capa de símbolos; los interruptores y las listas no necesitan teclado.
* **Botones con símbolo:** el pad de movimiento, el origen, el husillo, pausa, inicio, parada y las respuestas de una pregunta usan símbolos y la letra del eje en lugar de palabras, con los colores del programa de escritorio (verde para iniciar, azul para pausar, rojo para parar).
* **Avisos grabados:** el fin de un trabajo y la petición de herramienta pueden decirse con una voz grabada, en el idioma y el género que se ajusten (`sound_finish = voice:es:f`), desde la carpeta `voices` de la tarjeta; las grabaciones son las de EH3D-BUNGARD-GUI. El altavoz aún no está cableado en el firmware.
* **El trabajo se sigue de nuevo tras un reinicio:** desde que el operador inicia un trabajo, la pantalla guarda en su flash cuál es (su id, la máquina, su nombre); tras un corte de luz o un reinicio sigue el mismo trabajo, la siguiente lectura del servidor dice si aún corre, espera en un cambio de herramienta o ya terminó, y el botón de cancelar lo deja. El trabajo vive en el servidor. Escrito y probado en un ordenador; el firmware nunca se ha ejecutado en un módulo.
* **El tipo de máquina:** `machine_kind` en el archivo de ajustes (`cnc`, `laser` o `pnp`) decide lo que la pantalla puede ordenar. Solo una máquina CNC tiene el botón del husillo, y la puerta rechaza una orden de husillo en un láser o en una máquina pick and place diga lo que diga el resto de ajustes: la pantalla nunca dispara un láser ni arranca por sí sola un cabezal pick and place.
* **El cabezal de una máquina pick and place, solo lectura:** con `machine_kind = pnp` y una `server_machine`, la página de la máquina muestra la salud de su nodo de cabezal y, mientras EH3D-SERVER tenga `pnp_head_outputs_enabled`, el estado del dosificador de pasta y el porcentaje de los actuadores. La pantalla no tiene ningún botón que los encienda o apague. Probado solo en un ordenador.
* **Ocho idiomas en la pantalla:** los textos de las pantallas (las pestañas, los botones, las negativas de la compuerta y, en una máquina CNC, toda la verificación de calidad) están escritos en inglés, español, italiano, alemán, francés, portugués de Portugal, chino y japonés, en las tablas de las cabeceras, con fuentes hechas solo para los caracteres que la pantalla puede dibujar; el idioma se elige en una lista con desplazamiento en los ajustes. Los avisos y órdenes por voz están en los mismos ocho. Estos textos y fuentes solo se han probado en un ordenador, no en la pantalla real.
* **La pantalla dice qué falla y qué está desactualizado:** una línea de `hmi.cfg` que no se puede usar se muestra bajo la barra superior (qué línea, qué clave y por qué) en vez de ignorarse en silencio, y el servidor se comprueba al arrancar (un aviso claro si no responde en su puerto, `18200` por defecto). La barra superior indica conectado, sin conexión u otro servidor, y marca como antiguo lo que la pantalla muestra cuando el servidor no lo ha actualizado en `stale_after_s` segundos. La confirmación cuenta atrás hasta su cancelación (`confirm_timeout_ms`) y nombra la orden en el idioma del operario; las notas de la aplicación son textos en los 8 idiomas, ya no literales en inglés. La versión del firmware aparece en la barra de título y en los ajustes, y cada petición al servidor la lleva en las cabeceras `User-Agent` y `X-EH3D-Client`. `sdkconfig.defaults` fija el watchdog de tareas, la pila de la tarea principal y la detección de desbordamiento de pila, el firmware registra la pila que le queda a cada tarea y `tools/check_firmware_defaults.py` vigila estos ajustes. Escrito y probado en un ordenador; no ejecutado en un módulo.
* **Verificación de calidad y avisos, solo en una máquina CNC:** `machine_kind = cnc` añade una sexta página con el veredicto de la comprobación del trabajo con la cámara del cabezal de taladrado (OK, NO OK o no se puede juzgar), lo encontrado, el aro de LEDs, el perfil y la calibración, todo a través de EH3D-SERVER, y la pantalla dice el resultado en voz alta cuando `sound_check_ok` y `sound_check_bad` están definidos (un pitido o una voz grabada). Un láser o una máquina pick and place no tiene ni la página ni esos avisos, y los avisos del fin de trabajo y del cambio de herramienta funcionan en cualquier tipo de máquina. Escrito y probado en un ordenador; no visto en una pantalla real.

## 🔒 Seguridad y protección

| Amenaza | Defensa |
|---|---|
| Un toque o una orden por voz que mueve la máquina por accidente | un movimiento pide una confirmación en la pantalla con tiempo límite; una orden por voz siempre la pide; un sí hablado confirma solo con el ajuste `voice_confirm` activado (desactivado por defecto) |
| La pantalla empieza a mover con la parada por hardware pulsada | la parada por hardware es un pestillo: pulsada, o suelta pero sin reconocer en la pantalla, se rechaza todo movimiento y toda orden de husillo y se descarta lo que esperaba; una parada pulsada mientras espera una confirmación la cancela |
| Una máquina que no está lista | nada se mueve con el enlace sin armar, con la entrada de parada por hardware sin cablear (`hw_stop_required`, activado por defecto) o con el límite de husillo en 0 |
| Una palabra hablada tomada por una orden | las órdenes salen de una lista corta y fija por idioma, nunca de texto libre; una palabra que solo contiene una orden (`stopwatch`) no es una orden; las órdenes por voz están desactivadas hasta que el operador las activa |
| Un error de escritura en los ajustes | un valor fuera de rango o una clave desconocida se avisa y se queda el valor seguro por defecto; ningún interruptor se abre por un error |
| Un secreto en el firmware o en el repositorio | no se compila nada secreto; el token es un ajuste en su partición y nunca se muestra ni se registra |

**Lo que no se defiende:** la pantalla no es un dispositivo de seguridad y no puede cortar el accionamiento de la máquina; eso debe hacerlo la parada por hardware por sí sola. La pantalla nunca se ha ejecutado en un módulo, así que hoy no mueve ninguna máquina: su cliente de EH3D-SERVER solo se ha probado en un ordenador y sus movimientos a mano solo van al servidor con el interruptor `jog_send` (apagado de serie) y las órdenes del husillo aún no tienen enlace. El reconocimiento de voz se prueba como texto; el camino real del micrófono (cancelación de eco, ruido, acentos) no se ha probado. Quien tenga el módulo en las manos puede cambiar el archivo de ajustes.

## 🔌 Interfaces

| Interfaz | Qué es | Dónde |
|---|---|---|
| Archivo de ajustes | `hmi.cfg` en la partición `config`: líneas `clave = valor`; ver `hmi.cfg.example` y la tabla anterior | `core/hmi_config.hpp` |
| Entrada de parada por hardware | un GPIO (`HMI_HW_STOP_GPIO` en menuconfig), cableado a masa con su pull-up; contacto normalmente cerrado de fábrica, así un cable roto cuenta como pulsado (`hw_stop_normally_open` para uno normalmente abierto) | `main/board_p4.cpp` |
| Pantalla táctil | JD9365 MIPI-DSI de 800x1280 mediante LVGL 9; táctil: GT911, o GSL3680 con la tabla que tú aportas (docs/HARDWARE.md) | `main/module_p4.c`, `main/ui.cpp` |
| Sonido | códec ES8311 con amplificador de altavoz, para reproducir; el micrófono no se arranca, todavía nada graba | `main/module_p4.c` |
| microSD | la raíz de la tarjeta en `/sdcard`: se listan y leen archivos de taladrado, fresado, Gerber, DXF y ZIP y se escriben informes; solo se aceptan nombres de archivo simples | `core/sdfiles.hpp`, `main/module_p4.c` |
| EH3D-SERVER | HTTP con el token de acceso: `GET /api/v1/fleet` cada `poll_s` segundos, `POST /api/v1/machines/:id/jobs`, `POST /api/v1/jobs/:id/start`, `confirm` y `cancel` Inicia sesión como la aplicación `hmi` (`POST /api/v1/auth/login`, con `server_user` y `server_password`), renueva el inicio de sesión en el último cuarto de su vida y olvida el token ante un 401; muestra las negativas del servidor por código en el idioma del operador; lee `GET /api/v1/work/machines` y muestra el `detail` de las máquinas de los complementos, en rojo si una está bloqueada o en alarma. `GET /api/v1/work/machines/:id/position` (CNC) Con el segundo paso activado, la pantalla pide el código de seis cifras en un teclado (no en un puesto con `login_without_code`; un código de recuperación no se puede escribir ahí). | `core/server_link.hpp`, `core/machine_position.hpp`, `main/server_link.cpp` |
| Ajustes del servidor | `GET /api/v1/settings/contract` cada `settings_poll_s` segundos (inicio de sesión de administrador; hasta 1 MiB de respuesta); si no se puede leer el contrato en vivo, la pantalla muestra la copia que lleva, solo en lectura; un cambio de uno de siete ajustes (`PUT /api/v1/settings/values`, inicio de sesión de administrador, un teclado numérico u Activado/Desactivado y una pregunta) está desactivado por defecto (véase [docs/SETTINGS_CONTRACT.md](docs/SETTINGS_CONTRACT.md)) | `core/settings_contract.hpp`, `core/settings_page.hpp` |
| Valores en vigor sin ser administrador | `GET /api/v1/settings/values` cada `settings_values_poll_s` segundos con el `ETag` de la última respuesta en `If-None-Match` (cualquier sesión, unos pocos KB y nunca más de 16 KiB; un `304` cuesta unos pocos bytes); la página muestra los valores con los textos de la copia que lleva, solo en lectura, no guarda ningún secreto ni ruta del ordenador y avisa si el `contract_hash` del servidor no es el hash de la copia | `core/settings_values.hpp` |

## ⚙️ Configuración

Todo lo afinado es una línea de `hmi.cfg` (copia `hmi.cfg.example` a la partición `config`); un valor fuera de rango se avisa en el registro y se queda el valor por defecto. Los valores de abajo son los de por defecto; todos los de seguridad son los conservadores.

| Ajuste | Por defecto | Rango | Qué hace |
|---|---|---|---|
| `language` | `en` | `en es it de fr pt zh ja` | el idioma de las pantallas y de la voz |
| `confirm_moves` | on | on / off | pide confirmación para mover: desactívalo solo en el banco de pruebas |
| `confirm_timeout_ms` | 8000 | 1000 - 60000 | cuánto espera una confirmación |
| `jog_max_mm` | 20 | 1 - 200 | el movimiento manual más largo que envía la pantalla |
| `jog_send` | off | on / off | enviar al servidor los movimientos del panel manual como movimientos de la máquina (un paso cada vez; una flecha mantenida nunca se envía) |
| `spindle_max_rpm` | 24000 | 0 - 65535 | la velocidad máxima de husillo que pide (0: nunca arranca el husillo) |
| `spindle_rpm` | 12000 | 0 - 65535 | las vueltas que pide el botón del husillo (0: la velocidad que dice el trabajo); la compuerta las recorta a lo que da el husillo |
| `spindle_over` | clip | clip / refuse | una orden con más vueltas de las que da el husillo: se recorta a su velocidad máxima y se avisa, o se rechaza |
| `drill_format` | ask | ask / mils / inch-2.4-tz / inch-2.4-lz / metric-3.3-tz / metric-3.3-lz | el formato numérico de un taladrado que no lo declara; viaja como `drill_format` del trabajo. También se elige en los ajustes de la pantalla hasta el siguiente arranque |
| `hw_stop_required` | on | on / off | maneja la máquina solo con la entrada de parada por hardware cableada y suelta |
| `hw_stop_normally_open` | off | on / off | el pulsador de parada tiene contacto normalmente abierto (de fábrica: normalmente cerrado); entonces un cable roto no se detecta |
| `voice_orders` | off | on / off | acepta órdenes por voz |
| `voice_confirm` | off | on / off | acepta un sí hablado como confirmación de un movimiento |
| `token` | none | 8 - 64 characters | el token de acceso al servidor; solo escritura, nunca se muestra ni se registra |
| `orientation` | `auto` | `auto landscape portrait` | en vertical o en horizontal; `auto` sigue cómo está montado el módulo |
| `poll_s` | 3 | 1 - 60 | cada cuánto pide la pantalla la flota al servidor |
| `server_user` | ninguno | hasta 64 caracteres | el nombre con el que la pantalla inicia sesión, como la aplicación `hmi`; sin él usa `token` |
| `server_password` | ninguna | hasta 128 caracteres | solo de escritura, nunca se muestra ni se registra; el inicio de sesión necesita el nombre y la contraseña |
| `server_station_key` | ninguna | `eh3dst_...`, hasta 128 caracteres | solo de escritura: la clave del puesto de esta pantalla (Studio la registra en Seguridad, Puestos); con ella el inicio de sesión cuenta como hecho en la máquina, lo que el servidor exige para arrancar un trabajo con `auth_start_needs_station` encendido |
| `server_timeout_s` | 15 | 1 - 120 | cuánto puede durar un intento de una petición al servidor |
| `server_retries` | 2 | 0 - 5 | cuántos intentos más tras un fallo de red; una petición que crea algo nunca se envía dos veces tras un tiempo agotado |
| `server_plain_local` | off | on / off | HTTP en claro a un nombre terminado en `.local`; off: ese nombre exige `server_tls` y `server_pin` |
| `server_mdns` | off | on / off | buscar el servidor en la red local; esta pantalla aún no tiene resolutor, la dirección es `server_host` |
| `stale_after_s` | 15 | 2 - 3600 | los datos mostrados se marcan como antiguos cuando el servidor no los ha actualizado en estos segundos |
| `settings_contract` | on | on / off | leer de vez en cuando el contrato del servidor y mostrar sus ajustes en la página de ajustes (leer no cambia nada) |
| `settings_poll_s` | 600 | 30 - 86400 | cada cuánto se vuelve a leer el contrato; tras un fallo se reintenta pasado este tiempo, nunca más tarde de cinco minutos |
| `settings_values` | on | on / off | una sesión que no es de administrador lee la vista ligera de los valores en vigor (`GET /api/v1/settings/values`) en lugar de mostrar solo la copia; off: solo se intenta el contrato completo |
| `settings_values_poll_s` | 30 | 5 - 3600 | cada cuánto se pide la vista ligera; con el mismo `ETag` el servidor responde `304` sin cuerpo |
| `settings_write` | off | on / off | SEGURIDAD: la pantalla puede cambiar un ajuste del servidor (además exige un inicio de sesión de administrador y la clave en `settings_write_keys`) |
| `settings_write_keys` | none | hasta 32 nombres de clave | SEGURIDAD: las claves que la pantalla puede cambiar, entre las siete que puede enviar (`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s`, `tasks_enabled`); cualquier otra clave no se envía nunca; none = ninguna |
| `settings_block_running` | on | on / off | SEGURIDAD: ningún cambio de un ajuste del servidor mientras un trabajo corre o espera |
| `table_width_mm` | 0 | 0 - 5000 | el ancho de la mesa de la máquina para el aviso de una placa que no cabe; 0 = el que dice el servidor (el recorrido menos el desplazamiento) |
| `table_depth_mm` | 0 | 0 - 5000 | el fondo de la mesa; 0 = el que dice el servidor |

## 🚀 Inicio rápido

Necesitas un compilador de C++17 y CMake para las pruebas en el ordenador, y ESP-IDF 5.5.5 para el firmware (el objetivo ESP32-P4 del módulo).

```bash
build.bat            # the host tests (Windows)  -  ./build.sh on Linux
python -I tools/ci_validate.py
```

Cada versión publicada lleva las imágenes del firmware compiladas en GitHub Actions (ninguna se ha grabado ni probado en un módulo); para compilar una, `idf.py set-target esp32p4 && idf.py build` genera la imagen y una partición llamada `config` guarda `hmi.cfg`.

## 🧪 Pruebas

Las pruebas en el ordenador (`build.bat` o `./build.sh`, y luego `ctest`) son dieciocho programas y pasa todo: `test_hmi` (3399 comprobaciones) del archivo de ajustes, la compuerta (la parada siempre pasa, pestillo de la parada por hardware, confirmación, tiempo límite y vuelta del reloj, reglas de voz, interruptores), las órdenes y avisos por voz y los textos de pantalla en ocho idiomas; y `test_workflow` (473 comprobaciones) de la orientación y el toque, los archivos de la tarjeta (tipos, nombres seguros, orden), el lector de JSON, las peticiones y respuestas del servidor y el flujo de un trabajo desde la tarjeta hasta su final. Otros dos programas cubren los teclados (`test_keyboard`, 181 comprobaciones: cada ajuste tiene su teclado, los rangos del teclado numérico son los del archivo de ajustes, los decimales, el signo, las flechas, el teclado completo de cada idioma, la mayúscula, los símbolos y la longitud) y los avisos grabados (`test_notices`, 92 comprobaciones: el ajuste, el archivo de cada idioma y género). Tres programas más: `test_machine` (55 comprobaciones: los tipos de máquina, la negativa del husillo y la frase en cada idioma), `test_quality` (389 comprobaciones: las peticiones, la lectura del informe, cada hallazgo) y `test_locales` (los textos de los ocho idiomas: cada clave tiene texto en cada uno, nada está vacío ni es demasiado largo, y todo carácter que pueda dibujarse está en el rango de las fuentes generadas). Otro programa, `test_status` (390 comprobaciones: el informe de `hmi.cfg`, el estado del enlace y la edad de los datos, las notas, las órdenes con su cuenta atrás y la identificación del cliente). El programa `test_rack` (119 comprobaciones) cubre la barra del cambiador de herramientas: los huecos, el encadenado del taladrado y el fresado, la petición de la segunda versión, un servidor que no encadena, la espera de los huecos antes de un arranque, el final de una etapa y los ajustes de la barra. El programa `test_more` cubre las pequeñas reglas de la pantalla: los idiomas y sus idiomas de reserva, los archivos de sonido que un operario pone en la tarjeta, los avisos, la memoria del trabajo en curso, el giro del panel y los archivos de la tarjeta. Otro programa, `test_sim` (1824 comprobaciones), ejecuta la pantalla contra un servidor simulado que falla (sin respuesta, una página de router, un rechazo, un 503, una respuesta cortada), con una tormenta de fallos con semilla. Otro programa, `test_session` (7896 comprobaciones), cubre el inicio de sesión como la aplicación `hmi` y su renovación en el último cuarto de su vida, el olvido del token ante un 401, los reintentos (una petición que crea algo nunca se envía dos veces tras un tiempo agotado), los ajustes de conexión, el texto de los códigos de negativa del servidor en los ocho idiomas de las tablas y las máquinas de los complementos con su detalle. Un programa más, `test_settings` (296442 comprobaciones), cubre los ajustes del servidor: la copia del contrato que lleva la pantalla (183 ajustes en 18 grupos, cada uno con sus textos en ocho idiomas y un control que la pantalla conoce), la misma copia escrita como la escribe el servidor y leída de nuevo por el código que lee la respuesta en vivo, los documentos que la pantalla no entiende (solo lectura), el control y las comprobaciones de cada tipo, quién puede cambiar qué (nada por defecto), los pasos de un cambio (dos veces para un ajuste arriesgado, una tercera para un valor que el servidor llama más laxo de lo recomendado, nunca por voz), las respuestas del servidor por código y una tormenta de fallos con semilla fija contra un servidor simulado. El mismo programa cubre la vista ligera de los valores en vigor: la respuesta como la escribe el servidor, el `ETag` y el `304` contra un servidor simulado, el hash del contrato frente a la copia, los secretos y rutas que nunca se guardan, las respuestas cortadas, demasiado largas, de otro esquema u hostiles, el rol que decide qué se lee y una tormenta con semilla de roles y fallos. Un programa más, `test_touch` (17 comprobaciones), cubre la tabla del controlador táctil y sus paquetes de datos. Un programa más, `test_screen_net`, cubre la red de la pantalla: qué enlace se usa, los nombres y contraseñas que se aceptan, la orden `wifi` de la consola, las esperas y los textos en ocho idiomas. Otro, `test_parity`, cubre lo que la pantalla comparte con el programa de escritorio: la barra del cambiador de herramientas, la ficha del trabajo en curso, las etapas de un trabajo, el panel que mueve la máquina a mano y sus ajustes. El último, `test_tls_pin`, comprueba la clave fijada de HTTPS con cadenas de certificados reales; solo se compila donde está instalado mbedTLS, y la CI lo compila siempre. Además, `test_server_link` ejecuta los sockets del enlace (`main/server_link.cpp`) con sustitutos del cliente HTTP; se compila donde se compila `test_tls_pin`, y no con MSVC.

Autotest para el día en que la pantalla se encuentre con el hardware: `python tools/selftest.py` comprueba `hmi.cfg.example` (o `--cfg ARCHIVO`) con las reglas del firmware y arranca un servidor de juguete en el puerto 18200 para comprobar que sus respuestas son las que la pantalla espera; con `--server HOST:PUERTO` hace las mismas preguntas a un servidor real usando solo GET. No envía nada al hardware. Sus pruebas se ejecutan en la CI (`python -I -m unittest discover -s tools -p "test_*.py"`). Los pasos manuales en la pantalla están en [docs/HARDWARE_CHECKLIST.md](docs/HARDWARE_CHECKLIST.md).

## 🏗️ Compilación y publicación

La versión vive en `eh3d.project.json` y cada versión tiene su entrada en [CHANGELOG.md](CHANGELOG.md). `build.sh` / `build.bat` compilan y ejecutan las pruebas en el ordenador y `test.sh` / `test.bat` ejecutan las comprobaciones del repositorio. Las imágenes del firmware de una versión las compila el flujo `firmware-build` en GitHub Actions y se publican con su SHA-256 y su firma.

## 🩺 Resolución de problemas

| Síntoma | Qué hacer |
|---|---|
| No se mueve nada y la pantalla dice que la parada por hardware está pulsada o sin reconocer | Suelta el pulsador y pulsa el botón de reconocer de la pantalla: una parada que se soltó no se borra sola. |
| La pantalla dice que la máquina no está armada | En esta versión todavía no hay enlace con la máquina; la compuerta rechaza todo movimiento hasta que un enlace la arme. |
| La pantalla dice que la entrada de parada por hardware no está cableada | Cablea el pulsador de parada al pin fijado en menuconfig (`HMI_HW_STOP_GPIO`), o desactiva `hw_stop_required` solo en el banco. |
| Una orden por voz no hace nada | Las órdenes por voz están desactivadas por defecto: pon `voice_orders = on`. Las que mueven o giran piden un toque en la pantalla salvo que `voice_confirm` esté activado. |

## 📂 Estructura del repositorio

<p align="center">
  <img src="images/repository-structure.svg" alt="Estructura del repositorio EH3D-NODE-HMI-GUI" width="100%">
</p>

<details>
<summary>Versión en texto del árbol</summary>

```text
EH3D-NODE-HMI-GUI/
├── core/
│   ├── hmi_config.hpp lang.hpp                       el archivo de ajustes y sus valores seguros
│   ├── gate.hpp                                      la compuerta: confirmación, pestillo de la parada
│   ├── machine.hpp                                   el tipo de máquina
│   ├── voice.hpp                                     órdenes y avisos por voz en ocho idiomas
│   ├── orientation.hpp sdfiles.hpp                   diseños vertical y horizontal, archivos de la tarjeta
│   ├── server_link.hpp workflow.hpp job_memory.hpp   cliente del servidor y flujo de un trabajo
│   ├── machine_position.hpp                          dónde está una CNC, solo lectura
│   ├── settings_contract.hpp settings_page.hpp       los ajustes del servidor según su contrato
│   ├── settings_values.hpp                           la vista ligera de los valores
│   ├── job_tools.hpp                                 las herramientas de un archivo y las desactivadas
│   ├── rack.hpp stage_notice.hpp                     la barra del cambiador de herramientas y el aviso de etapa
│   ├── quality.hpp                                   la verificación de calidad y el aro de LEDs
│   ├── gsl3680.hpp                                   la tabla del táctil y sus paquetes
│   ├── ui_text.hpp keyboard.hpp notices.hpp          textos, teclados y avisos
│   ├── locales.hpp locales_gen.hpp font_ranges.hpp   los ocho idiomas y rangos de fuente
│   └── wav.hpp                                       las grabaciones y los pitidos de los avisos
├── main/
│   ├── app_main.cpp                                  arranque, ajustes, el bucle de la compuerta
│   ├── ui.cpp ui.hpp                                 las pantallas LVGL y el botón de parada
│   ├── fonts/                                        las fuentes: del latín al japonés
│   ├── board_p4.cpp board.hpp                        el módulo: pantalla, sonido, entrada de parada
│   ├── module_p4.c module_p4.h                       los controladores de cada parte del módulo
│   ├── touch_gsl3680.cpp                             el controlador táctil GSL3680
│   ├── server_link.cpp server_link.hpp               los sockets del cliente del servidor
│   └── idf_component.yml Kconfig.projbuild           lista de componentes y pines de menuconfig
├── tests/                                            pruebas en el ordenador de los ajustes, la compuerta, la voz y los textos de pantalla
├── locales/                                          los nombres de los ocho idiomas
├── profiles/                                         perfiles de ajustes de otras pantallas, como la de Bungard
├── docs/                                             las notas de hardware y las fuentes de los dos dibujos
├── tools/                                            comprobación de CI, de README y herramientas de dibujos
├── CMakeLists.txt                                    el proyecto ESP-IDF
├── partitions.csv                                    el reparto de la flash con dos ranuras
├── hmi.cfg.example                                   cada ajuste con su valor por defecto y su rango
├── sdkconfig.defaults                                ajustes de ESP-IDF para el módulo ESP32-P4
├── sdkconfig.board.p4                                el perfil de placa con el Wi-Fi del módulo
├── net/                                              la radio: ninguna, o el ESP32-C6 (p4)
├── dependencies.lock                                 las versiones exactas de los componentes
├── images/                                           banner y las imágenes de Arquitectura y Estructura del repositorio
├── .github/                                          flujos de CI y de publicación, plantillas de issues y pull requests
├── build.sh build.bat                                compila y ejecuta las pruebas en el ordenador con un panel en vivo
├── eh3d.project.json                                 manifiesto: versión, rol, madurez y comando de compilación
├── CHANGELOG.md                                      qué cambió en cada versión
├── SECURITY.md SUPPORT.md                            cómo informar de una vulnerabilidad y dónde preguntar
├── CONTRIBUTING.md CODE_OF_CONDUCT.md LICENSE        cómo contribuir, el código de conducta y la licencia
└── bump_manifest_version.py                          utilidad de versión del manifiesto
```

</details>

## 🗺️ Hoja de ruta y límites conocidos

**Límites conocidos hoy**

* Nada se ha ejecutado en un módulo: el firmware se compila, pero no se ha grabado ni probado; los tiempos del panel y sus órdenes de arranque son los del controlador JD9365 por defecto y pueden necesitar los de este panel.
* La pantalla llega a la máquina solo a través de un trabajo de EH3D-SERVER; sus movimientos a mano (movimiento manual, origen, un lugar guardado) pasan por la compuerta y luego, solo con el interruptor `jog_send` encendido (apagado de serie), van al servidor como movimientos de la máquina, un eje cada vez; una flecha mantenida nunca se envía, y un movimiento que falla a medias hace que la pantalla olvide dónde está el cabezal. Las órdenes del husillo aún no tienen enlace. El cliente del servidor y la tarjeta nunca se han ejecutado en un módulo.
* Los pines de la parada por hardware, la retroiluminación y el amplificador hay que comprobarlos con el esquema de la unidad. El táctil es un GT911, o un GSL3680 con una tabla que aportas tú (aquí no se distribuye); ninguno se ha probado en un módulo.
* El reconocedor de voz y el altavoz todavía no están en el firmware; las órdenes y avisos se prueban como texto.
* La lógica de los programas de escritorio (formatos, controlador, flota) no se reutiliza: las pantallas siguen al programa de escritorio, pero las reglas se reescriben en C++.

**Siguiente**

* Compilar el firmware y arrancar el módulo: pantalla, táctil y sonido.
* Escribir el enlace con EH3D-SERVER y con el nodo, y llenar las demás pestañas de las pantallas.
* Añadir el reconocedor de voz y el altavoz, y probarlos con cancelación de eco.
* Cablear un pulsador de parada real y probar el pestillo en una máquina.

## 🌍 Idiomas

El README y los textos existen en inglés, español, francés, italiano, alemán, chino, japonés y portugués de Portugal.

## 🔗 Proyectos relacionados

* [EH3D-DRILLPRO](https://github.com/JuanenRac/EH3D-DRILLPRO): el programa de escritorio que siguen las pantallas
* [EH3D-ROUTEPRO](https://github.com/JuanenRac/EH3D-ROUTEPRO): el programa de fresado; comparte el archivo de máquina y la biblioteca del protocolo
* [EH3D-SERVER](https://github.com/JuanenRac/EH3D-SERVER): el centro de la familia: ejecuta los trabajos de todos los clientes
* [EH3D-NODE-BUNGARD](https://github.com/JuanenRac/EH3D-NODE-BUNGARD): el nodo del puerto serie de la unidad de control de la máquina
* [EH3D-COMMON](https://github.com/JuanenRac/EH3D-COMMON): las partes comunes de la familia (formatos, controlador, flota, temas)

## 📚 Documentación

* Los ajustes: `hmi.cfg.example` lista cada clave con su valor por defecto y su rango.
* El hardware: los pines del módulo y las notas que acompañan a la demo del fabricante, en `docs/HARDWARE.md`.
* Los ajustes del servidor en la pantalla, qué puede cambiar y qué no hace nunca: `docs/SETTINGS_CONTRACT.md`.
* [Registro de cambios](CHANGELOG.md)

## 🤝 Contribuir y comunidad

* Antes de una pull request ejecuta las pruebas en el ordenador (`./build.sh` o `build.bat`) y `python -I tools/ci_validate.py`: todo debe pasar. Mira [CONTRIBUTING.md](CONTRIBUTING.md) y el [código de conducta](CODE_OF_CONDUCT.md).
* El README existe en ocho idiomas: un cambio del texto se hace en los ocho archivos, y los dos dibujos salen de `docs/architecture.json` y `docs/structure.json` con `tools/make_architecture.py` y `tools/make_structure.py`.
* Nada que permita a la pantalla mover una máquina cambia sin una prueba de la compuerta que lo cubra y una nota de lo observado en hardware.
* Informa de una vulnerabilidad en privado: [SECURITY.md](SECURITY.md). Preguntas, ideas e informes: electrohobby3d@gmail.com ([SUPPORT.md](SUPPORT.md)).

## 👤 AUTOR

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 📜 LICENCIA

Software: GPL-3.0-or-later. Véase [LICENSE](LICENSE). Los diseños de hardware de la suite usan CERN OHL-S.
