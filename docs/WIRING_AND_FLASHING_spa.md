# EH3D-NODE-HMI-GUI: guía de cableado y grabación

[English](WIRING_AND_FLASHING.md) · **Español** · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Manual de usuario](USER_MANUAL_spa.md)

> **Nada de lo que se describe aquí se ha probado en una placa, un módulo ni una máquina.** Todo sale del código fuente, de sus ajustes y de los archivos publicados. Compruebe cada pin con el esquema de su placa y con un polímetro, quite la herramienta y tenga una mano en el interruptor general. Nada de esto es un sistema de seguridad.

*Traducción sin revisión de un hablante nativo; la referencia es la página en inglés.*

La pantalla táctil genérica de 10,1 pulgadas para una CNC, un láser o una pick and place; cliente de EH3D-SERVER.

## 1. Qué necesita

- El módulo Guition JC8012P4A1C (ESP32-P4, 10,1 pulgadas, variante de panel nueva).
- Un cable USB de datos y un ordenador con Python. Opcionalmente una tarjeta microSD.

## 2. Placa y alimentación

**Compruebe la revisión del chip antes que nada.** La imagen publicada declara en su cabecera ESP32-P4 de revisión **v3.1 a v3.99**; un módulo con un chip anterior (v1.x) no puede ejecutarla. Esta orden muestra la revisión:

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

Alimente el módulo por su toma USB. No se ha comprobado la corriente que necesita ni el uso de su conector de batería.

## 3. Cableado: entradas y salidas

Pantalla, táctil y sonido van cableados dentro del módulo; solo se añade la entrada de parada opcional. Los pines salen de la demo del fabricante y no están verificados:

| Señal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| Reset de la pantalla | 27 |
| Reset / interrupción del táctil | 22 / 21 |
| Retroiluminación (HMI_BACKLIGHT_GPIO) | 23 |
| Habilitación del amplificador (HMI_AMP_GPIO) | 20 |
| Entrada de parada (HMI_HW_STOP_GPIO) | -1 |

**Red.** El módulo no tiene puerto Ethernet (el esquema del fabricante no muestra ninguno), así que el único enlace es el Wi-Fi de su ESP32-C6. La imagen de la placa `p4` se une a la red Wi-Fi que se indique en la pantalla (Ajustes, `Wi-Fi: Configurar`) o en la consola serie (`wifi set "nombre" "contraseña"`, `wifi status`, `wifi forget`). Esa imagen compila, pero nunca se ha ejecutado en un módulo. La contraseña se guarda sin cifrar en la flash de la pantalla, nunca en `hmi.cfg`.

## 4. Parada física

Las imágenes publicadas se compilan con `HMI_HW_STOP_GPIO = -1`: **no hay parada cableada**, así que con `hw_stop_required = on` (por defecto) la pantalla se niega a controlar la máquina. Para leer un botón hay que compilar desde el código actual:

1. `idf.py set-target esp32p4` y después `idf.py menuconfig`, menú `EH3D HMI`: fije `HMI_HW_STOP_GPIO`. No se sabe qué pin del conector del módulo está libre: consulte su esquema.
2. Cablee un contacto **normalmente cerrado (NC)** entre ese pin y masa (el pin tiene resistencia de subida).
3. `idf.py build` y `idf.py -p COM5 flash`.
4. Prueba: reconozca con el lazo cerrado, suelte un cable (parada inmediata, movimientos rechazados), reinicie con el cable suelto (sigue parada).

- Las releases hasta la 0.2.1 leen el contacto como normalmente **abierto**, y así un cable cortado no se ve. Desde la 0.2.2 se lee como normalmente cerrado.
- Con un botón NO ponga `hw_stop_normally_open = on`; entonces un cable cortado no se detecta.
- La pantalla no forma parte de la cadena de parada: el botón debe cortar el variador por sí mismo.

## 5. Grabación del firmware

Descargue `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` y `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` en una misma carpeta desde la [última release](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest) (0.2.1 al escribir esto; use los nombres más recientes).

Compruebe la descarga en PowerShell. Los dos valores deben ser iguales; si no, no use el archivo.

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

Instale esptool, conecte la placa con un cable USB de datos y busque su puerto en el Administrador de dispositivos (`COM5` es un ejemplo). Si el puerto no aparece, mantenga BOOT, pulse RESET y suelte BOOT. `flash_id` debe responder antes de grabar nada.

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

La imagen completa se graba en la dirección `0x0`; borra lo que la pantalla hubiera guardado (no la partición de ajustes en `0xC20000`). El `-app.bin` está pensado para actualizaciones por red, que esta pantalla aún no hace.

Los archivos `.sig` son las firmas de la publicación. El firmware no tiene actualización propia y no comprueba ninguna, y la grabación por cable tampoco, así que compruebe el SHA-256.

Ajustes: meta `hmi.cfg` en la partición de ajustes con el generador SPIFFS de ESP-IDF (requiere ESP-IDF instalado; este camino no se ha probado):

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

En `hmi.cfg` los comentarios van en líneas propias. `config.bin` contiene su token o contraseña: no lo comparta. Un módulo con táctil GSL3680 necesita además `gsl3680.fw` (se crea con `python tools/gsl3680_table.py` a partir de una tabla del fabricante que no se distribuye) en la tarjeta o en la carpeta `cfg`.

Ponga `machine_kind` en `cnc`, `laser` o `pnp`; para una Bungard añada las líneas de `profiles/bungard.cfg`.

### HTTPS: el certificado

**Desde la próxima versión, un `server_host` terminado en `.local` exige HTTPS.** Una pantalla configurada con ese nombre y sin TLS deja de hablar con el servidor al actualizarse, incluido su botón de paro, hasta que tenga el pin (o se escriba una dirección privada, o `server_plain_local = on`). Tenga a mano el paro físico. Estos pasos no se han probado en un módulo real.

1. En el ordenador del servidor, en la carpeta de EH3D-SERVER, cree el certificado y ponga delante el proxy HTTPS (detalles en `docs/DEPLOY.md` de EH3D-SERVER; ponga su nombre y su dirección). Edite `/etc/caddy/Caddyfile` con el mismo nombre y dirección antes de recargar. El script imprime el **pin de la clave** (44 caracteres):

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. Escriba `tls_cert_file = /etc/eh3d-server/eh3d.crt` en `server.cfg` y reinicie el servidor. La página de seguridad de Studio (Claves) también muestra el pin.
3. Escriba en el `hmi.cfg` de la pantalla:

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. Grabe `hmi.cfg` en la partición de ajustes con las órdenes de arriba (la imagen sustituye toda la partición: ponga `gsl3680.fw` en la misma carpeta si el módulo lo necesita) y reinicie la pantalla.

Una línea que no se pueda usar aparece bajo la barra superior. La renovación del certificado conserva la clave, así que el pin no cambia.

## 6. Primer arranque

1. Dé corriente al módulo. La pantalla debe encenderse; sin `hmi.cfg` usa los valores seguros por defecto.
2. Una línea de `hmi.cfg` que no se pueda usar aparece bajo la barra superior.
3. Toque una página para comprobar el táctil; el idioma se elige en `hmi.cfg`.
4. Lea el registro serie en busca de avisos (115200 baudios). No está confirmado por qué toma del módulo sale.

## 7. Cómo comprobarlo

- La pantalla se enciende, muestra la versión del firmware y responde al tacto.
- Con una tarjeta microSD aparecen sus archivos de trabajo.
- El registro no tiene las líneas `the display does not start` ni `no sound`.
- Sin parada cableada se rechaza toda orden a la máquina.
- El archivo de ajustes se puede comprobar en un ordenador, en una copia del repositorio:

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. Lo que no se sabe

- Los pines libres del conector del módulo, el pin del amplificador y la toma de la consola.
- Si los pines de retroiluminación y táctil coinciden con su unidad y qué controlador táctil lleva.
- Si el Wi-Fi de la imagen `p4` funciona: con el firmware que trae el ESP32-C6 y con la tarjeta microSD en uso a la vez.
