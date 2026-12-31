# EH3D-NODE-HMI-GUI: guia de cablagem e gravação

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · **Português**

[Manual do utilizador](USER_MANUAL_por.md)

> **Nada do que aqui se descreve foi experimentado numa placa, num módulo ou numa máquina.** Tudo vem do código-fonte, das suas definições e dos ficheiros publicados. Confirme cada pino com o esquema da sua placa e com um multímetro, retire a ferramenta e mantenha uma mão no interruptor geral. Nada disto é um sistema de segurança.

*Tradução sem revisão de um falante nativo; a página em inglês é a referência.*

O ecrã tátil genérico de 10,1 polegadas para uma CNC, um laser ou uma pick and place; cliente do EH3D-SERVER.

## 1. O que é preciso

- O módulo Guition JC8012P4A1C (ESP32-P4, 10,1 polegadas, nova variante de painel).
- Um cabo USB de dados e um computador com Python. Opcionalmente um cartão microSD.

## 2. Placa e alimentação

**Confirme primeiro a revisão do chip.** A imagem publicada declara no cabeçalho ESP32-P4 revisão **v3.1 a v3.99**; um módulo com um chip mais antigo (v1.x) não a consegue executar. Este comando mostra a revisão:

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

Alimente o módulo pela sua toma USB. A corrente necessária e o uso do conector de bateria não foram verificados.

## 3. Cablagem: entradas e saídas

Ecrã, tátil e som estão ligados dentro do módulo; só se acrescenta a entrada de paragem opcional. Os pinos vêm da demonstração do fabricante e não estão verificados:

| Sinal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| Reset do ecrã | 27 |
| Reset / interrupção do tátil | 22 / 21 |
| Retroiluminação (HMI_BACKLIGHT_GPIO) | 23 |
| Ativação do amplificador (HMI_AMP_GPIO) | 20 |
| Entrada de paragem (HMI_HW_STOP_GPIO) | -1 |

**Rede.** O módulo não tem porta Ethernet (o esquema do fabricante não mostra nenhuma), por isso a única ligação é o Wi-Fi do seu ESP32-C6. A imagem da placa `p4` liga-se à rede Wi-Fi indicada no ecrã (Definições, `Wi-Fi: Configurar`) ou na consola série (`wifi set "nome" "palavra-passe"`, `wifi status`, `wifi forget`). Essa imagem compila, mas nunca correu num módulo. A palavra-passe fica guardada sem cifra na flash do ecrã, nunca em `hmi.cfg`.

## 4. Paragem física

As imagens publicadas são compiladas com `HMI_HW_STOP_GPIO = -1`: **não há paragem ligada**, pelo que com `hw_stop_required = on` (predefinição) o ecrã recusa comandar a máquina. Para ler um botão é preciso compilar a partir do código atual:

1. `idf.py set-target esp32p4` e depois `idf.py menuconfig`, menu `EH3D HMI`: defina `HMI_HW_STOP_GPIO`. Não se sabe que pino do conector do módulo está livre: consulte o esquema.
2. Ligue um contacto **normalmente fechado (NC)** entre esse pino e a massa (o pino tem resistência de pull-up).
3. `idf.py build` e `idf.py -p COM5 flash`.
4. Teste: reconheça com o laço fechado, solte um fio (paragem imediata, movimentos recusados), reinicie com o fio solto (continua parado).

- As releases até à 0.2.1 leem o contacto como normalmente **aberto**, e um fio cortado não é visto. A partir da 0.2.2 é lido como normalmente fechado.
- Com um botão NO defina `hw_stop_normally_open = on`; um fio cortado não é então detetado.
- O ecrã não faz parte da cadeia de paragem: o botão tem de cortar o variador por si mesmo.

## 5. Gravação do firmware

Transfira `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` e `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` para a mesma pasta a partir da [última release](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest) (0.2.1 à data da escrita; use os nomes mais recentes).

Verifique a transferência no PowerShell. Os dois valores têm de ser iguais; caso contrário não use o ficheiro.

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

Instale o esptool, ligue a placa com um cabo USB de dados e procure a porta no Gestor de Dispositivos (`COM5` é um exemplo). Se a porta não aparecer, mantenha BOOT, prima RESET e largue BOOT. `flash_id` deve responder antes de gravar.

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

A imagem completa é gravada no endereço `0x0`; apaga o que o ecrã tivesse guardado (não a partição de definições em `0xC20000`). O `-app.bin` destina-se a atualizações por rede, que este ecrã ainda não faz.

Os ficheiros `.sig` são as assinaturas da versão publicada. O firmware não tem atualização própria e não verifica nenhuma, nem a gravação por cabo, por isso confirme o SHA-256.

Definições: coloque `hmi.cfg` na partição de definições com o gerador SPIFFS do ESP-IDF (requer ESP-IDF instalado; este caminho não foi experimentado):

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

Em `hmi.cfg` os comentários vão em linhas próprias. `config.bin` contém o seu token ou palavra-passe: não o partilhe. Um módulo com tátil GSL3680 precisa ainda de `gsl3680.fw` (criado com `python tools/gsl3680_table.py` a partir de uma tabela do fabricante que não é distribuída) no cartão ou na pasta `cfg`.

Defina `machine_kind` como `cnc`, `laser` ou `pnp`; para uma Bungard acrescente as linhas de `profiles/bungard.cfg`.

### HTTPS: o certificado

**A partir da próxima versão, um `server_host` terminado em `.local` exige HTTPS.** Um ecrã configurado com esse nome e sem TLS deixa de falar com o servidor depois da atualização, incluindo o botão de paragem, até ter o pin (ou se escrever um endereço privado, ou `server_plain_local = on`). Tenha à mão a paragem física. Estes passos não foram experimentados num módulo real.

1. No computador do servidor, na pasta do EH3D-SERVER, crie o certificado e coloque o proxy HTTPS à frente (detalhes em `docs/DEPLOY.md` do EH3D-SERVER; use o seu nome e endereço). Edite `/etc/caddy/Caddyfile` com o mesmo nome e endereço antes de recarregar. O script mostra o **pin da chave** (44 caracteres):

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. Escreva `tls_cert_file = /etc/eh3d-server/eh3d.crt` em `server.cfg` e reinicie o servidor. A página de segurança do Studio (Chaves) também mostra o pin.
3. Escreva no `hmi.cfg` do ecrã:

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. Grave o `hmi.cfg` na partição de definições com os comandos acima (a imagem substitui toda a partição: coloque `gsl3680.fw` na mesma pasta se o módulo precisar) e reinicie o ecrã.

Uma linha que não possa ser usada aparece sob a barra superior. A renovação do certificado mantém a chave, pelo que o pin não muda.

## 6. Primeiro arranque

1. Ligue o módulo. O ecrã deve acender; sem `hmi.cfg` usa as predefinições seguras.
2. Uma linha de `hmi.cfg` que não sirva aparece por baixo da barra superior.
3. Toque numa página para verificar o tátil; o idioma escolhe-se em `hmi.cfg`.
4. Leia o registo série à procura de avisos (115200 baud). Não está confirmado por que toma do módulo sai.

## 7. Como verificar

- O ecrã acende, mostra a versão do firmware e responde ao toque.
- Com um cartão microSD são listados os ficheiros de trabalho.
- O registo não tem `the display does not start` nem `no sound`.
- Sem paragem ligada, todas as ordens à máquina são recusadas.
- O ficheiro de definições pode ser verificado num computador, numa cópia do repositório:

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. O que não se sabe

- Os pinos livres do conector do módulo, o pino do amplificador e a toma da consola.
- Se os pinos de retroiluminação e tátil coincidem com a sua unidade e que controlador tátil tem.
- Se o Wi-Fi da imagem `p4` funciona: com o firmware que o ESP32-C6 traz e com o cartão microSD em uso ao mesmo tempo.
