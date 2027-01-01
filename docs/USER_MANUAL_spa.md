# EH3D-NODE-HMI-GUI: manual de usuario

[English](USER_MANUAL.md) · **Español** · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Guía de cableado y grabación](WIRING_AND_FLASHING_spa.md)**

La pantalla táctil genérica de 10,1 pulgadas (Guition JC8012P4A1C, ESP32-P4) para una CNC, un láser o una máquina pick and place. Es un cliente de EH3D-SERVER y usa el mismo código que la pantalla Bungard; `machine_kind` y los perfiles de ajustes deciden lo que muestra. Solo una CNC tiene husillo y comprobación visual; la pantalla nunca dispara un láser ni arranca un cabezal pick and place.

Estado: reglas probadas en un ordenador contra un servidor simulado; las imágenes compilan. **Nunca se ha grabado ni ejecutado en un módulo, ni hablado con un servidor o una máquina reales.**

## Cableado

**Todos los pines y conexiones siguientes son los que define el código. Ninguno se ha comprobado en una placa real: considérelos sin confirmar y verifíquelos con el esquema de su placa y con un polímetro.**

Pines tomados de la demo del fabricante del módulo (variante de panel nueva). La pantalla no se cablea a la máquina salvo una entrada de paro opcional.

| Señal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- Entrada de paro: de fábrica contacto **normalmente cerrado** a masa (con pull-up): pulsar o cortar un cable es paro. Con un botón normalmente abierto ponga `hw_stop_normally_open = on`; entonces un cable cortado no se ve. Las releases hasta la 0.2.1 la leen como normalmente abierta; desde la 0.2.2 se lee como normalmente cerrada. El botón que corta el accionamiento debe ser un circuito aparte que no dependa de la pantalla.
- Un módulo con controlador táctil GSL3680 necesita una tabla que aporta usted: conviértala con `python tools/gsl3680_table.py` en `gsl3680.fw` y póngala en la tarjeta o en la partición config. No se distribuye.

## Puesta en marcha

1. Use la imagen de la release o constrúyala con `idf.py set-target esp32p4` e `idf.py build`.
2. En menuconfig fije `HMI_HW_STOP_GPIO`. Con `hw_stop_required = on` (por defecto) y sin pin, la pantalla se niega a controlar la máquina.
3. Copie `hmi.cfg.example` a `hmi.cfg` y grábelo en la partición `config`. Los comentarios van en líneas propias. El repositorio no tiene herramienta que escriba esa partición.
4. Ponga `server_host` y `token`, o `server_user` y `server_password`; para HTTPS `server_tls = on` y `server_pin`. Un nombre terminado en `.local` exige HTTPS: vea [el certificado](WIRING_AND_FLASHING_spa.md).
5. Una microSD lleva los archivos de trabajo (y voces opcionales).
6. Fije `machine_kind` (`cnc`, `laser` o `pnp`) y añada un perfil como `profiles/bungard.cfg` si corresponde.

**Red.** El módulo no tiene puerto Ethernet (el esquema del fabricante no muestra ninguno), así que el único enlace es el Wi-Fi de su ESP32-C6. La imagen de la placa `p4` se une a la red Wi-Fi que se indique en la pantalla (Ajustes, `Wi-Fi: Configurar`) o en la consola serie (`wifi set "nombre" "contraseña"`, `wifi status`, `wifi forget`). Esa imagen compila, pero nunca se ha ejecutado en un módulo. La contraseña se guarda sin cifrar en la flash de la pantalla, nunca en `hmi.cfg`.

## Pantallas

| Página | Significado |
|---|---|
| Máquinas y estaciones | La flota leída del servidor cada `poll_s` segundos. |
| Trabajo | Archivos de la tarjeta, el elegido, su tamaño frente a la mesa y envío como trabajo en espera. |
| Máquina | Iniciar, pausar, parar, progreso; en CNC además la ficha del trabajo, la barra de herramientas y movimientos a mano. En pick and place, además el nodo del cabezal, el dosificador y los actuadores, solo lectura. |
| Ajustes | Idioma, voz, brillo, valores de `hmi.cfg` y ajustes del servidor (solo lectura salvo que se habilite). |
| Visor | Todavía una ficha vacía. |

La barra superior muestra el enlace y marca los datos antiguos. Un movimiento u orden de husillo abre una confirmación con cuenta atrás. Una línea de `hmi.cfg` que no sirve se muestra bajo la barra.

## Interfaces

La pantalla no ofrece API. Llama a EH3D-SERVER (puerto 18200) para la flota, los trabajos y las paradas; entre sus peticiones:

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## Ajustes

Una línea `clave = valor` en `hmi.cfg`; un valor erróneo se informa y queda el valor seguro por defecto. `hmi.cfg.example` lista todas las claves y rangos.

| Clave | Por defecto | Significado |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`, `laser` o `pnp`. |
| `language / theme` | `en / forge` | Idioma y tema. |
| `orientation` | `auto` | `auto`, `landscape`, `portrait` (`auto` es apaisado hasta que haya sensor de inclinación). |
| `brightness_percent / idle_dim_s` | `80 / 120` | Brillo y atenuado. |
| `server_host / server_port` | `— / 18200` | El servidor; vacío: no se controla nada. Sin TLS solo una dirección privada; un nombre `.local` exige TLS. |
| `server_tls / server_pin` | `off / —` | HTTPS con clave pública fijada. |
| `server_plain_local` | `off` | On: HTTP en claro a un nombre `.local` (el token viaja sin cifrar). |
| `server_machine` | — | Máquina del servidor. |
| `token` | — | Token, solo escritura. |
| `server_user / server_password` | — | Sesión como aplicación `hmi`. Con el segundo paso activado, la pantalla pide el código de seis cifras en un teclado (no en un puesto con `login_without_code`; un código de recuperación no se puede escribir ahí). |
| `server_station_key` | — | Clave de puesto, para que un inicio cuente como hecho en la máquina. |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | Confirmación de movimientos y husillo. |
| `jog_max_mm` | `20` | Jog máximo, mm. |
| `jog_send` | `off` | Enviar al servidor los movimientos a mano. |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | Velocidad máxima (0: nunca), pedida, `clip` o `refuse`. |
| `drill_format` | `ask` | Formato de archivos de taladrado que no declaran ninguno. |
| `hw_stop_required` | `on` | Exigir la entrada de paro cableada. |
| `hw_stop_gpio` | `-1` | GPIO del botón de parada (2..5, 28..33, 46..53); `-1`: el pin elegido al compilar la imagen. La lista de pines no está confirmada: hay que comprobarla en una placa contra el esquema del módulo. |
| `hw_stop_normally_open` | `off` | Contacto del botón de paro normalmente abierto en vez de cerrado. |
| `link_idle_ms / stale_after_s` | `3000 / 15` | Enlace inactivo y antigüedad de los datos. |
| `stop_retries / stop_retry_ms` | `10 / 1000` | Reintentos de una parada que no llegó. |
| `settings_write / settings_write_keys` | `off / —` | Permitir cambiar ajustes del servidor (administrador). |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | Avisos, órdenes y «sí» hablados. |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | Sin movimiento durante un trabajo, límites, subir Z antes. |
| `jog_board_z_mm` | `0` | Profundidad de la placa bajo el origen; 0: Z no se mueve a mano. |
| `rack_places / rack_check` | `1-14 / on` | Posiciones del cambiador y su comprobación. |
| `table_width_mm / table_depth_mm` | `0 / 0` | Tamaño de la mesa; 0: el del servidor. |
| `server_timeout_s / server_retries` | `15 / 2` | Tiempo de un intento e intentos tras un fallo de red. |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | Ficha del trabajo, encadenado de la barra, ventana entre programas. |
| `clock_utc_offset_min` | `0` | Minutos desde UTC de la hora de fin. |
| `volume_percent` | `60` | Volumen de los avisos. |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | Avisos: fin del trabajo, cambio de herramienta, fin del taladrado. |
| `sound_check_ok / sound_check_bad` | `off / off` | Avisos de la comprobación visual. |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | Pasos del movimiento manual, el inicial, flecha mantenida. |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | Velocidades del movimiento manual, mm/min. |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | Tramo de la flecha mantenida, altura para cruzar la placa, bajada bajo ella (mm). |
| `settings_contract / settings_poll_s` | `on / 600` | Leer los ajustes del servidor. |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | Vista ligera de esos ajustes; sin cambios mientras hay trabajo. |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | Se leen, pero **todavía no tienen efecto**: la pantalla no se atenúa. |

## Seguridad y comportamiento de parada

- Parar, pausar e informar siempre pasan la compuerta. Una parada desde pantalla, voz o entrada la enclava hasta reconocerla en pantalla con el botón suelto.
- La parada tiene su propia tarea y se reintenta (`stop_retries`); si no se puede entregar, la pantalla lo dice. **Una parada por red puede fallar: use el botón físico.**
- Lo que la pantalla dice de una parada es lo que contestó el servidor: enviada, nada que parar, rechazada o no entregada. Una petición aceptada no prueba que la máquina haya parado. Una línea roja se queda mientras no conste que alguna parada llegó.
- Una parada también anula las órdenes que esperaban en la pantalla: un inicio, una reanudación o un «herramienta cambiada» dados antes y aún sin enviar (el enlace estaba ocupado) no se envían, y la pantalla lo dice. Si una de ellas ya iba de camino, la parada se vuelve a enviar detrás.
- Un enlace sin TLS (`server_tls = off`, de fábrica) lleva una marca fija arriba, un ojo y `HTTP`: el token y la contraseña viajan en claro por la red local.
- Los ajustes muestran, debajo de la versión, la memoria libre de la pantalla; se vuelve a leer cada vez que se abre la página.
- Una máquina que el servidor dice que es solo un modelo (no se mueve nada real) pone una única marca arriba, una `S`, mientras sea la máquina de la pantalla.
- Movimientos y husillo piden confirmación; una orden hablada siempre, y las órdenes habladas vienen apagadas.
- Sin entrada de paro cableada (y `hw_stop_required`) no se controla la máquina.
- Una flecha mantenida nunca se envía; un movimiento que falla a medias hace que la pantalla olvide la posición.
- Los ajustes del servidor solo se cambian con `settings_write`, una clave listada y un administrador; nunca por voz.
- **Esta pantalla no es un sistema de seguridad.**

## Códigos de error

Motivos por los que la pantalla rechaza una orden (se muestran traducidos):

| Código | Significado |
|---|---|
| `HardwareStop` | Paro pulsado o sin reconocer. |
| `NoHardwareStop` | No hay entrada de paro cableada. |
| `NotArmed` | Máquina sin armar. |
| `VoiceOrdersOff` | Órdenes habladas apagadas. |
| `SpindleDisabled` | `spindle_max_rpm = 0`. |
| `NoSpindleHere` | Este tipo de máquina no tiene husillo. |
| `SpindleTooFast` | Supera el límite del husillo y `spindle_over = refuse`. |
| `JobRunning` | Hay un trabajo en marcha: sin movimiento a mano. |

Un rechazo del servidor se muestra con su texto en su idioma cuando la pantalla conoce el código; un problema de `hmi.cfg` nombra línea, clave y motivo.

## Solución de problemas

| Síntoma | Qué revisar o hacer |
|---|---|
| Pantalla encendida sin táctil. | Módulo GSL3680 sin `gsl3680.fw`; mire el registro. Una tabla de otro panel da posiciones erróneas. |
| Sin conexión. | Compruebe lo que dice la línea Wi-Fi de Ajustes (vea Puesta en marcha); después `server_host`, puerto, regla de dirección local, pin. |
| Se rechaza todo movimiento. | Lea el motivo: suele faltar el pin de paro o armar. |
| Un ajuste parece ignorado. | Lea la línea bajo la barra; sin comentario `#` tras un valor. |
| Ajustes del servidor en solo lectura. | Hace falta administrador con `admin:policy` y `settings_write` aquí y en el servidor. |
| Se rechaza un archivo de taladrado. | Fije `drill_format`; el archivo no declara formato numérico. |
| Datos marcados como antiguos. | El servidor no actualiza desde hace `stale_after_s`; revíselo. |

## Límites

- Archivos de 512 KB como máximo desde la tarjeta.
- El reconocimiento de voz y la ruta del altavoz no están en el firmware.
- No están escritos el enlace directo con el nodo de la máquina ni las órdenes de husillo.
- Sin sensor de inclinación; pestaña de visor vacía.
- El Wi-Fi de la imagen nunca se ha probado en un módulo, y no hay Ethernet.
- No se ha probado en un panel que esta pantalla con `profiles/bungard.cfg` sustituya a la de Bungard.

## Sin probar en hardware

Pantalla, táctil, sonido, tarjeta, entrada de paro, red, conexión con el servidor, actualización y vuelta atrás: nada ha funcionado en un módulo.

Siga HARDWARE_CHECKLIST.md; `python tools/selftest.py` comprueba `hmi.cfg` sin ningún hardware.
