# EH3D-NODE-HMI-GUI: manual do utilizador

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · **Português**

**[Guia de cablagem e gravação](WIRING_AND_FLASHING_por.md)**

O ecrã tátil genérico de 10,1 polegadas (Guition JC8012P4A1C, ESP32-P4) para CNC, laser ou máquina pick and place. É um cliente do EH3D-SERVER com o mesmo código do ecrã Bungard; `machine_kind` e os perfis de definições escolhem o que mostra. Só uma CNC tem árvore e verificação visual; o ecrã nunca dispara um laser nem arranca uma cabeça pick and place.

Estado: regras testadas num computador contra um servidor simulado; as imagens compilam. **Nunca foi gravado nem executado num módulo, nem ligado a um servidor ou máquina reais.**

## Cablagem

**Todos os pinos e ligações seguintes são os que o código define. Nenhum foi verificado numa placa real: considere-os por confirmar e verifique-os com o esquema da placa e um multímetro.**

Pinos retirados da demonstração do fabricante do módulo (nova variante de painel). À máquina não se liga nada além de uma entrada de paragem opcional.

| Sinal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- Entrada de paragem: de fábrica um contacto **normalmente fechado** à massa (pull-up): premir ou cortar um fio é paragem. Com um botão normalmente aberto defina `hw_stop_normally_open = on`; um fio cortado não é então visto. As releases até à 0.2.1 leem-na como normalmente aberta; a partir da 0.2.2 é lida como normalmente fechada. O botão que corta o acionamento tem de ser um circuito separado, independente do ecrã.
- Um módulo com controlador tátil GSL3680 precisa de uma tabela fornecida por si: converta-a com `python tools/gsl3680_table.py` para `gsl3680.fw` e coloque-a no cartão ou na partição config. Não é distribuída.

## Primeira configuração

1. Use a imagem da release ou compile com `idf.py set-target esp32p4` e `idf.py build`.
2. Em menuconfig defina `HMI_HW_STOP_GPIO`. Com `hw_stop_required = on` (predefinição) e sem pino, o ecrã recusa comandar a máquina.
3. Copie `hmi.cfg.example` para `hmi.cfg` e grave-o na partição `config`. Comentários em linhas próprias. O repositório não tem ferramenta que escreva essa partição.
4. Defina `server_host` e `token`, ou `server_user` e `server_password`; para HTTPS `server_tls = on` e `server_pin`. Um nome terminado em `.local` exige HTTPS: ver [o certificado](WIRING_AND_FLASHING_por.md).
5. Um cartão microSD leva os ficheiros de trabalho (e vozes opcionais).
6. Defina `machine_kind` (`cnc`, `laser` ou `pnp`) e acrescente um perfil como `profiles/bungard.cfg` se servir.

**Rede.** O módulo não tem porta Ethernet (o esquema do fabricante não mostra nenhuma), por isso a única ligação é o Wi-Fi do seu ESP32-C6. A imagem da placa `p4` liga-se à rede Wi-Fi indicada no ecrã (Definições, `Wi-Fi: Configurar`) ou na consola série (`wifi set "nome" "palavra-passe"`, `wifi status`, `wifi forget`). Essa imagem compila, mas nunca correu num módulo. A palavra-passe fica guardada sem cifra na flash do ecrã, nunca em `hmi.cfg`.

## Ecrãs

| Página | Significado |
|---|---|
| Máquinas e estações | A frota lida do servidor a cada `poll_s` segundos. |
| Trabalho | Ficheiros do cartão, o escolhido, o tamanho face à mesa, envio como trabalho em espera. |
| Máquina | Iniciar, pausar, parar, progresso; em CNC também a ficha do trabalho, a barra de ferramentas e movimentos manuais. Em pick and place, também o nó da cabeça, o doseador e os atuadores, só de leitura. |
| Definições | Idioma, voz, brilho, valores de `hmi.cfg` e definições do servidor (só leitura salvo ativação). |
| Visualizador | Ainda uma ficha vazia. |

A barra superior mostra a ligação e assinala dados antigos. Um movimento ou ordem de árvore abre uma confirmação com contagem decrescente. Uma linha de `hmi.cfg` que não serve aparece por baixo da barra.

## Interfaces

O ecrã não oferece API. Chama o EH3D-SERVER (porta 18200) para frota, trabalhos e paragens; entre os pedidos:

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## Definições

Uma linha `chave = valor` em `hmi.cfg`; um valor errado é comunicado e fica a predefinição segura. `hmi.cfg.example` lista todas as chaves e intervalos.

| Chave | Predefinição | Significado |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`, `laser` ou `pnp`. |
| `language / theme` | `en / forge` | Idioma e tema. |
| `orientation` | `auto` | `auto`, `landscape`, `portrait` (`auto` é horizontal enquanto não houver sensor de inclinação). |
| `brightness_percent / idle_dim_s` | `80 / 120` | Brilho e escurecimento. |
| `server_host / server_port` | `— / 18200` | O servidor; vazio: nada é controlado. Sem TLS apenas um endereço privado; um nome `.local` exige TLS. |
| `server_tls / server_pin` | `off / —` | HTTPS com chave pública fixada. |
| `server_plain_local` | `off` | On: HTTP em claro para um nome `.local` (o token viaja sem cifra). |
| `server_machine` | — | Máquina do servidor. |
| `token` | — | Token, só escrita. |
| `server_user / server_password` | — | Sessão como aplicação `hmi`. Com o segundo passo ativo, o ecrã pede o código de seis algarismos num teclado (não num posto com `login_without_code`; não é possível escrever aí um código de recuperação). |
| `server_station_key` | — | Chave de estação, para um arranque contar como feito na máquina. |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | Confirmação de movimentos e árvore. |
| `jog_max_mm` | `20` | Jog máximo, mm. |
| `jog_send` | `off` | Enviar ao servidor os movimentos manuais. |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | Velocidade máxima (0: nunca), pedida, `clip` ou `refuse`. |
| `drill_format` | `ask` | Formato de ficheiros de furação que não o declaram. |
| `hw_stop_required` | `on` | Exigir a entrada de paragem ligada. |
| `hw_stop_gpio` | `-1` | GPIO do botão de paragem (2..5, 28..33, 46..53); `-1`: o pino escolhido na compilação da imagem. A lista de pinos não está confirmada: confirmar numa placa com o esquema do módulo. |
| `hw_stop_normally_open` | `off` | Contacto do botão de paragem normalmente aberto em vez de fechado. |
| `link_idle_ms / stale_after_s` | `3000 / 15` | Ligação inativa e idade dos dados. |
| `stop_retries / stop_retry_ms` | `10 / 1000` | Novas tentativas de uma paragem que não chegou. |
| `settings_write / settings_write_keys` | `off / —` | Permitir alterar definições do servidor (administrador). |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | Avisos, ordens e «sim» falados. |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | Sem movimento durante um trabalho, limites, subir Z primeiro. |
| `jog_board_z_mm` | `0` | Profundidade da placa abaixo do zero; 0: Z não se move à mão. |
| `rack_places / rack_check` | `1-14 / on` | Lugares do trocador e verificação. |
| `table_width_mm / table_depth_mm` | `0 / 0` | Tamanho da mesa; 0: o do servidor. |
| `server_timeout_s / server_retries` | `15 / 2` | Tempo de uma tentativa e tentativas após falha de rede. |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | Ficha do trabalho, encadeamento da barra, janela entre programas. |
| `clock_utc_offset_min` | `0` | Minutos desde UTC da hora de fim. |
| `volume_percent` | `60` | Volume dos avisos. |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | Avisos: fim do trabalho, troca de ferramenta, fim da furação. |
| `sound_check_ok / sound_check_bad` | `off / off` | Avisos da verificação visual. |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | Passos do movimento manual, o inicial, seta premida. |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | Velocidades do movimento manual, mm/min. |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | Troço da seta premida, altura para atravessar a placa, descida abaixo dela (mm). |
| `settings_contract / settings_poll_s` | `on / 600` | Ler as definições do servidor. |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | Vista leve dessas definições; sem alterações durante um trabalho. |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | São lidas, mas **ainda não têm efeito**: o ecrã não escurece. |

## Segurança e comportamento de paragem

- Parar, pausar e informar passam sempre. Uma paragem pelo ecrã, voz ou entrada fica retida até a reconhecer no ecrã com o botão solto.
- A paragem tem a sua tarefa e é repetida (`stop_retries`); se não chegar, o ecrã diz. **Uma paragem por rede pode falhar: use o botão físico.**
- O que o ecrã diz de uma paragem é o que o servidor respondeu: enviada, nada para parar, recusada ou não entregue. Um pedido aceite não prova que a máquina parou. Uma linha vermelha fica enquanto não constar que alguma paragem chegou.
- Uma paragem anula também as ordens que esperavam no ecrã: um início, uma retoma ou um «ferramenta trocada» dados antes e ainda não enviados (a ligação estava ocupada) não são enviados, e o ecrã di-lo. Se uma delas já ia a caminho, a paragem é enviada outra vez atrás dela.
- Uma ligação sem TLS (`server_tls = off`, de fábrica) tem uma marca fixa no topo, um olho e `HTTP`: o token e a palavra-passe circulam em claro na rede local.
- As definições mostram, por baixo da versão, a memória livre do ecrã; é lida de novo sempre que a página é aberta.
- Uma máquina que o servidor diz ser apenas um modelo (nada real se move) põe uma única marca no topo, um `S`, enquanto for a máquina do ecrã.
- Movimentos e árvore pedem confirmação; uma ordem falada sempre, e as ordens faladas vêm desligadas.
- Sem entrada de paragem ligada (com `hw_stop_required`) nada comanda a máquina.
- Uma seta mantida nunca é enviada; um movimento que falha a meio faz o ecrã esquecer a posição.
- As definições do servidor só mudam com `settings_write`, uma chave listada e um administrador; nunca por voz.
- **Este ecrã não é um sistema de segurança.**

## Códigos de erro

Motivos pelos quais o ecrã recusa uma ordem (mostrados traduzidos):

| Código | Significado |
|---|---|
| `HardwareStop` | Paragem premida ou por reconhecer. |
| `NoHardwareStop` | Sem entrada de paragem ligada. |
| `NotArmed` | Máquina não armada. |
| `VoiceOrdersOff` | Ordens faladas desligadas. |
| `SpindleDisabled` | `spindle_max_rpm = 0`. |
| `NoSpindleHere` | Este tipo de máquina não tem árvore. |
| `SpindleTooFast` | Acima do limite e `spindle_over = refuse`. |
| `JobRunning` | Há um trabalho a correr: sem movimento manual. |

Uma recusa do servidor aparece no seu idioma quando o código é conhecido; um problema de `hmi.cfg` indica linha, chave e motivo.

## Resolução de problemas

| Sintoma | O que verificar ou fazer |
|---|---|
| Ecrã aceso sem toque. | Módulo GSL3680 sem `gsl3680.fw`; ver o registo. A tabela de outro painel dá posições erradas. |
| Sem ligação. | Confirme o que diz a linha Wi-Fi das Definições (ver Primeira configuração); depois `server_host`, porta, regra do endereço local, pin. |
| Todos os movimentos recusados. | Ler o motivo: normalmente falta o pino de paragem ou armar. |
| Uma definição parece ignorada. | Ler a linha por baixo da barra; sem comentário `#` depois de um valor. |
| Definições do servidor só de leitura. | É preciso um administrador com `admin:policy` e `settings_write` aqui e no servidor. |
| Ficheiro de furação recusado. | Definir `drill_format`; o ficheiro não declara o formato. |
| Dados marcados como antigos. | O servidor não atualiza há `stale_after_s`; verificar. |

## Limites

- Ficheiros de 512 KB no máximo a partir do cartão.
- Reconhecimento de voz e caminho do altifalante não estão no firmware.
- A ligação direta ao nó da máquina e as ordens de árvore não estão escritas.
- Sem sensor de inclinação; visualizador vazio.
- O Wi-Fi da imagem nunca foi experimentado num módulo, e não há Ethernet.
- Não se experimentou num painel que este ecrã com `profiles/bungard.cfg` substitua o da Bungard.

## Não experimentado em hardware

Imagem, toque, som, cartão, entrada de paragem, rede, ligação ao servidor, atualização e recuo: nada correu num módulo.

Siga HARDWARE_CHECKLIST.md; `python tools/selftest.py` verifica `hmi.cfg` sem hardware.
