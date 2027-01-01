<!-- =============================================================================
EH3D-NODE-HMI-GUI
Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/EH3D_BANNER.svg" alt="EH3D-NODE-HMI-GUI banner" width="100%">
</p>

# 🖥️ EH3D-NODE-HMI-GUI

<p align="center"><a href="README.md">🇺🇸 English</a> | <a href="README_spa.md">🇪🇸 Español</a> | <a href="README_fra.md">🇫🇷 Français</a> | <a href="README_ita.md">🇮🇹 Italiano</a> | <a href="README_deu.md">🇩🇪 Deutsch</a> | <a href="README_zho.md">🇨🇳 中文</a> | <a href="README_jpn.md">🇯🇵 日本語</a> | 🇵🇹 <b>Português</b></p>

### Um ecrã tátil de 10,1 polegadas com um ESP32-P4 que controla sozinho uma máquina CNC, um laser ou uma máquina pick and place: os ecrãs e o fluxo dos programas de secretária, em oito idiomas, avisos e ordens por voz, e uma paragem por hardware que não passa pelo ecrã.

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL%203.0--or--later-blue.svg" alt="GPL 3.0 or later">
  <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20ESP--IDF-00599C.svg" alt="C++17 and ESP-IDF">
  <img src="https://img.shields.io/badge/Languages-8-00E5FF.svg" alt="Languages">
  <img src="https://img.shields.io/badge/Version-0.2.6-0f6cbd.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-FFB020.svg" alt="Maturity">
</p>

---

**Verificação de honestidade - o que corre hoje:** as regras do ecrã estão escritas em C++17 e testadas num computador: o ficheiro de definições com os valores seguros por omissão, a comporta que cada movimento e cada ordem do fuso tem de passar (uma confirmação no ecrã, o trinco da paragem por hardware, a ligação armada), as ordens e avisos por voz em oito idiomas, os textos dos ecrãs, os esquemas na vertical e na horizontal, os ficheiros do microSD e o cliente do EH3D-SERVER (os pedidos, a leitura da frota e o fluxo de um trabalho desde um ficheiro do cartão até ao fim). O firmware ESP-IDF com os ecrãs LVGL está escrito para o módulo Guition JC8012P4A1C e as suas imagens são compiladas no GitHub Actions e publicadas com cada versão, mas **não foi gravado nem executado num módulo**; nunca falou com um servidor real, e os movimentos da própria máquina (movimento manual, origem) só vão para o servidor com o interruptor `jog_send` (desligado de origem); a ligação direta ao nó ainda não está escrita.

---

> **Estado de segurança (safety) e de segurança informática:** isto não é um sistema de segurança (safety). A paragem que protege as pessoas e a máquina é um botão por hardware que corta o acionamento por si, ligado à parte deste ecrã; o ecrã só o lê, mostra-o e recusa-se a mover o que quer que seja enquanto estiver premido ou por reconhecer. Um movimento ou uma ordem do fuso pede uma confirmação no ecrã, uma ordem por voz pede-a sempre, e as ordens por voz estão desligadas até o operador as ligar. Não uses este ecrã para operar uma máquina até toda a cadeia ter sido testada numa real. O projeto é independente: não é feito, aprovado nem apoiado pela Bungard Elektronik ou pela Guition, e os nomes de produtos aparecem apenas para dizer com que máquinas e módulos se destina a funcionar.

## 📋 Num relance

| | |
|---|---|
| Versão | `0.2.6` |
| Maturidade | Estrutura inicial |
| Testes | 18 programas de teste no computador (381034 verificações contadas) |
| Tecnologias | C++17, ESP-IDF 5.5, LVGL 9, ESP32-P4 |
| Em hardware real | Não: o firmware não foi gravado nem executado num módulo e nada foi ligado a uma máquina |

**Ir para:** [Visão geral](#-visão-geral) · [Arquitetura](#-arquitetura) · [Início rápido](#-início-rápido) · [Testes](#-testes) · [Estrutura](#-estrutura-do-repositório) · [Relacionados](#-projetos-relacionados)

## 🚦 Estado do projeto

Cada linha é uma parte deste repositório e a luz diz até onde chega hoje. É escrita com o que o repositório consegue demonstrar (testes, compilações, execuções), não com o que está previsto.

🟢 Feito e verificado · 🟡 Funciona, com limites conhecidos · 🟠 Feito a meio ou ainda por verificar · 🔴 Por fazer ou a não funcionar

| Área | Estado | O que significa aqui |
|---|---|---|
| Software | 🟠 | O projeto ESP-IDF (ESP32-P4, LVGL 9, o ficheiro de definições na sua própria partição) está escrito e as versões publicadas trazem as suas imagens; nenhuma foi gravada num módulo. |
| Testes | 🟡 | Passam 18 programas de teste no computador (`ctest`): 381034 verificações do ficheiro de definições, da comporta, das ordens e avisos por voz, dos teclados, dos avisos gravados, do cliente do servidor e dos textos dos ecrãs em oito idiomas. |
| Regras de segurança | 🟡 | Todo o movimento e toda a ordem do fuso passam pela comporta: confirmação no ecrã, trinco da paragem por hardware que só um reconhecimento no ecrã levanta com o botão solto, nenhum movimento com a ligação por armar. Coberto por testes; nunca experimentado com um botão de paragem real. |
| Voz | 🟡 | As ordens e avisos por voz são reconhecidos e formulados em oito idiomas e testados como texto; não se usou nenhum microfone nem altifalante. |
| Ecrãs | 🟠 | Os ecrãs máquina, trabalho (microSD), máquinas e estações e definições estão escritos, na horizontal e na vertical, com o aspeto do programa de secretária; o separador visor ainda é um cartão vazio. Só existe um desenho do esquema, não uma captura de um módulo. |
| Hardware real | 🔴 | Nenhum módulo executou este firmware, o seu cliente do EH3D-SERVER só foi testado num computador e nada foi ligado a uma máquina. |
| Documentação | 🟡 | README em oito idiomas, a referência das definições e as notas de hardware. |
| Servidor e cartão | 🟡 | Os ficheiros do microSD (listagem, nomes seguros, tipos), os pedidos ao EH3D-SERVER, a leitura da frota e o fluxo de um trabalho (enviá-lo pronto, iniciá-lo pela comporta, segui-lo, responder à mudança de ferramenta) são testados num computador com respostas do servidor escritas à mão; os sockets e o controlador do cartão nunca correram num módulo. |

## 🎯 Visão geral

* A **comporta**: todo o movimento e toda a ordem do fuso, venha de um toque ou da voz, passa por um único sítio que decide executá-lo, pedir uma confirmação ou recusá-lo com um motivo; uma paragem passa sempre.
* O **ficheiro de definições** `hmi.cfg`: todo o valor afinado (idioma, brilho, o servidor, os interruptores de segurança, a voz) é uma linha de um ficheiro na sua própria partição, nunca um número no código; um valor fora do intervalo é assinalado e fica o valor seguro por omissão.
* A **voz**: avisos falados (trabalho terminado, mudança de ferramenta, erro, ligação perdida, paragem por hardware) e uma lista curta e fixa de ordens por voz em oito idiomas; as ordens que só param entendem-se dentro de uma frase, as que movem ou rodam têm de ser ditas inteiras e pedem sempre uma confirmação.
* Os **ecrãs**: a máquina (movimento manual, origem, fuso, início, paragem), o trabalho, o visor, as máquinas e estações do servidor e as definições, pela ordem e com os nomes do programa de secretária; o botão de paragem está sempre no topo.
* A **placa face à mesa** e o **fim de um trabalho**: ao escolher no cartão um ficheiro de furação ou de rota, o tamanho da sua caixa é comparado com a mesa da máquina (o curso que o servidor indica menos o desvio, ou `table_width_mm` e `table_depth_mm` de `hmi.cfg`); uma placa que não cabe nem deitada nem rodada é avisada na página do trabalho com o seu tamanho e o que excede, e o trabalho continua permitido (o servidor recusa o que cai fora da mesa). Um trabalho cancelado ou falhado é mostrado como tal com o motivo do servidor, nunca é tomado por terminado (não toca o aviso de fim) e é guardado para continuar a partir dos furos já feitos; o que o servidor anota de um trabalho que pede mais do que o fuso dá é mostrado ao criá-lo.
* O **módulo**: o Guition JC8012P4A1C (ESP32-P4 com 32 MB de RAM externa, ecrã tátil MIPI-DSI de 10,1 polegadas e 800x1280, um ESP32-C6 para o Wi-Fi, o codec ES8311 com amplificador de altifalante e a entrada de microfone ES7210). O painel da unidade é o novo.
* **Na vertical ou na horizontal:** a definição `orientation` (`auto`, `landscape`, `portrait`) roda a imagem do painel: na horizontal (1280 x 800) o trabalho, a vista em planta e o pad de movimento ficam em três colunas sobre a barra de posição, na vertical (800 x 1280) empilham-se; o toque cai onde se toca no ecrã em ambos.
* **O microSD e o servidor, como um só fluxo:** o cartão lista os ficheiros de furação e fresagem; o ecrã envia o ficheiro escolhido ao EH3D-SERVER como um trabalho que espera pronto, o operador inicia-o pela comporta, e o progresso, as paragens para mudança de ferramenta e o fim voltam da frota em tempo real, tal como nos programas de secretária e no nó. A resposta do servidor a cada trabalho fica guardada no cartão.
* **As ferramentas do ficheiro e o fuso:** ao escolher um ficheiro, a página do trabalho mostra o que ele contém (as ferramentas, o seu diâmetro e quantos furos ou cortes cada uma tem) e uma ficha por ferramenta: um toque desliga-a ou liga-a, e o trabalho segue para o servidor sem ela (`skip_tools`); com todas desligadas não se envia nada. Mostra também o fuso que a máquina leva (`original` ou `vfd`) com as suas rotações, como o servidor as indica. Escrito e testado num computador (`core/job_tools.hpp`); não visto num módulo.
* **A comporta respeita o fuso:** uma ordem de fuso leva as rotações que pede (`spindle_rpm`, o que o botão do fuso pede) e a comporta nunca a deixa passar o menor valor entre `spindle_max_rpm` e a velocidade máxima do fuso que a máquina leva, como o servidor a diz. Com `spindle_over = clip` (por omissão) uma ordem que pede mais é reduzida a essa velocidade e o ecrã avisa; com `refuse` é recusada com um motivo. A confirmação mostra as rotações que o fuso vai mesmo receber. Escrito e testado num computador; não visto num módulo.
* **Um trabalho parado continua:** quando um trabalho sai da máquina, o ecrã pergunta ao servidor como terminou; um cancelado ou falhado é mostrado como parado, com os furos (cortes) que fez, e um botão envia de novo o mesmo ficheiro com `skip` igual aos já feitos, de modo que só se fura ou fresa o resto. As ferramentas desligadas continuam desligadas e o arranque passa pela comporta como qualquer outro. Escrito e testado num computador; não visto num módulo. Quando o servidor responde a `resume-from` (guarda o pedido de cada trabalho), o ecrã pede-lhe o trabalho novo em vez de reenviar o ficheiro, pelo que um trabalho continua mesmo depois de reiniciar o ecrã e sem ficheiro; o trabalho novo fica apenas pronto, a página indica o trabalho de que continua e o operador inicia-o pela porta. A um servidor antigo (sem essa rota) responde-se como antes, com o ficheiro que o ecrã guarda.
* **Furar e depois fresar:** um ficheiro de furação e um de fresagem escolhidos um a seguir ao outro são dois programas de um só trabalho: quando o servidor diz que a furação terminou, a fresagem é criada e espera que o operador a inicie, depois da troca de ferramenta, e a página do trabalho nomeia o programa seguinte. Escrito e testado num computador; não visto num módulo.

## 🧩 Papel no EH3D

EH3D-NODE-HMI-GUI é o ecrã próprio do operador de uma máquina CNC, um laser ou uma máquina pick and place (o mesmo hardware do EH3D-NODE-BUNGARD-HMI): ocupa o lugar do PC junto à máquina e é mais um cliente do EH3D-SERVER, tal como o EH3D-DRILLPRO, o EH3D-ROUTEPRO e o EH3D-BUNGARD-GUI. Um trabalho que o ecrã envia do microSD é planeado pelo servidor e está no mesmo instante nos programas de secretária; um trabalho iniciado num programa de secretária mostra aqui o seu progresso; o servidor executa-o na máquina através do nó da máquina. Os movimentos diretos do ecrã (movimento manual, origem) vão usar o mesmo nó, e essa ligação ainda não está escrita.

## 🏛️ Arquitetura

<p align="center">
  <img src="images/architecture.svg" alt="Arquitetura de EH3D-NODE-HMI-GUI: quem o usa, o que contém e de que depende" width="100%">
</p>

Como as partes deste repositório se encaixam: quem fala com ele, o que contém e de que depende. O desenho sai de `docs/architecture.json` e é verificado contra o código.

## 🖼️ Capturas de ecrã

<p align="center">
  <img src="images/screenshots/screen-machine.png" alt="machine screen lying down" width="100%">
</p>

<p align="center"><em>O ecrã da máquina na horizontal, em inglês: o trabalho, a vista em planta e o pad de movimento em três colunas, a posição e o botão de paragem na barra. Um desenho do esquema feito com os textos do firmware, não uma captura de um módulo.</em></p>

<p align="center">
  <img src="images/screenshots/screen-portrait.png" alt="machine screen standing up" width="40%">
</p>

<p align="center"><em>O mesmo ecrã na vertical, em alemão: os cartões empilham-se e a barra de posição fica em baixo.</em></p>

<p align="center">
  <img src="images/screenshots/screen-card.png" alt="files of the microSD card" width="100%">
</p>

<p align="center"><em>A página do trabalho (aqui em italiano): os ficheiros de furação e fresagem do microSD, o escolhido e o botão que o envia ao servidor como um trabalho que espera pronto.</em></p>

<p align="center">
  <img src="images/screenshots/screen-fleet.png" alt="machines and stations" width="100%">
</p>

<p align="center"><em>Máquinas e estações (aqui em português): todas as máquinas do servidor por estação, com o seu estado e o progresso do trabalho, como os veem os programas de secretária.</em></p>

<p align="center">
  <img src="images/screenshots/screen-confirm.png" alt="confirmation of a move" width="100%">
</p>

<p align="center"><em>Um movimento pede uma confirmação antes de acontecer o que quer que seja (aqui em espanhol).</em></p>

<p align="center">
  <img src="images/screenshots/screen-stop.png" alt="hardware stop pressed" width="100%">
</p>

<p align="center"><em>A paragem por hardware está premida: o ecrã di-lo, esbate os botões que movem e recusa-se a mover o que quer que seja até a libertação ser reconhecida (aqui em japonês).</em></p>

## ✨ Funcionalidades

* **Uma paragem que não se esquece:** o botão de paragem está sempre no topo e funciona sempre; a paragem por hardware fica trancada e só um reconhecimento no ecrã, com o botão solto, a levanta.
* **A paragem de um laser avisa quando não chegou:** com `machine_kind = laser`, o botão de paragem envia a paragem de emergência do servidor para a máquina (`POST /work/machines/{id}/emergency-stop`, com ou sem trabalho) e mantém o cancelamento do trabalho como reserva para um servidor anterior a essa rota; quando a resposta diz que a paragem não chegou ao controlador da máquina (`controller.sent` é falso), fica uma linha vermelha no ecrã, nos oito idiomas, até que uma paragem chegue, e a paragem é tentada de novo. Escrito e testado num computador; não visto num módulo.
* **A paragem de uma CNC do plugin `cnc`:** essa máquina não tem no servidor a paragem de máquina, pelo que o botão de paragem envia a sua paragem de emergência (`POST /work/machines/{id}/emergency-stop`): o trabalho termina e a máquina fica encravada até um administrador a libertar. Antes da primeira leitura da frota o ecrã envia as duas paragens.
* **A barra mostra onde está uma máquina CNC, só de leitura:** com `machine_kind = cnc` o ecrã lê `GET /work/machines/{id}/position` de `server_machine` em cada leitura da frota e mostra a posição de trabalho X, Y, Z em mm. Por aqui nada se move. Traços, nunca um número antigo, quando a resposta falta, não está completa ou os dados são antigos; a um servidor que recusa só se pergunta de vez em quando. Escrito e testado num computador; não visto num módulo nem com um servidor real.
* **Pausa, retomar e troca de ferramenta:** o botão de pausa retém o trabalho no servidor (nunca o cancela) e um botão deixa-o continuar; numa troca de ferramenta, um botão responde depois de a ferramenta ser trocada. Um trabalho de furação ou fresagem para no fim do furo ou percurso em curso e espera com a cabeça afastada; Retomar deixa-o continuar e, com o fuso parado, pergunta duas vezes, cada uma com a sua própria frase. A paragem é enviada por uma tarefa própria, para o trabalho que o servidor mostra na máquina (também um lançado a partir do computador), com três tentativas e uma espera curta, e premir a paragem por hardware também a envia; se não puder ser enviada, o ecrã di-lo. Escrito e testado num computador; o firmware nunca correu num módulo.
* **Programas G-code a partir do cartão:** um ficheiro `.nc`, `.gcode` ou `.tap` é enviado ao EH3D-SERVER como um trabalho G-code próprio (nunca emparelhado com um de furação ou fresagem) que fica pronto; o operador inicia-o pelo gate, pode pô-lo em pausa e retomá-lo (o servidor retém trabalhos G-code), e um parado continua pelo servidor a partir das linhas já feitas. O servidor verifica o programa em relação à máquina e recusa-o com o seu motivo numa máquina que não aceita G-code. Escrito e testado num computador; o firmware nunca correu num módulo. Enquanto um trabalho que continua espera antes do primeiro movimento, o ecrã avisa que ao deixá-lo continuar a máquina volta ao ponto onde parou e arranca o fuso que o programa tinha ligado; quando o servidor não continua por si só, o ecrã mostra o motivo.
* **A barra do trocador de ferramentas (regras e verificações):** numa máquina cujo modelo diz ATC, cada ferramenta do trabalho recebe um lugar na barra (de 1 a 14, as brocas pequenas primeiro); o arranque é recusado com uma frase enquanto uma ferramenta não tem lugar, um lugar não está definido ou duas ferramentas partilham um (`rack_check`); o pedido do trabalho leva os lugares e o encadeamento da furação e da fresagem (`request_version` 2, `rack_chain`; um servidor que o recusa recebe o trabalho outra vez sem eles); e uma furação que termina com uma fresagem por vir é uma etapa própria, com o seu aviso (`sound_stage`) e uma linha que diz que a fresagem se segue (`stage_window`), e não o fim do trabalho. A janela para escolher os lugares à mão ainda não está neste ecrã.
* **Confirmação antes do movimento:** um movimento ou uma ordem do fuso mostra o que vai fazer e espera um toque, com tempo limite; um novo pedido ou uma ligação perdida descarta-o.
* **Oito idiomas, também por voz:** inglês, espanhol, italiano, alemão, francês, português de Portugal, chinês e japonês nos ecrãs, nos avisos falados e nas ordens por voz.
* **Seguro por omissão:** cada interruptor de segurança tem a sua definição e começa na posição prudente: ordens por voz desligadas, confirmação por voz desligada, confirmação ligada, paragem por hardware exigida.
* **O teclado certo para cada definição:** um número escreve-se num teclado numérico que conhece o intervalo e as casas decimais dessa definição (as setas movem-no uma unidade, um valor fora do intervalo não é aceite); um texto, como o endereço do servidor ou o token, num teclado completo com as teclas do idioma em uso (tremas, acentos, til, cedilha), com uma maiúscula de uma letra e uma camada de símbolos; os interruptores e as listas não precisam de teclado.
* **Botões com símbolo:** o pad de movimento, a origem, o fuso, pausa, início, paragem e as respostas a uma pergunta usam símbolos e a letra do eixo em vez de palavras, com as cores do programa de secretária (verde para iniciar, azul para pausar, vermelho para parar).
* **Avisos gravados:** o fim de um trabalho e o pedido de ferramenta podem ser ditos por uma voz gravada, no idioma e no género definidos (`sound_finish = voice:es:f`), a partir da pasta `voices` do cartão; as gravações são as do EH3D-BUNGARD-GUI. O altifalante ainda não está ligado no firmware.
* **O trabalho volta a ser seguido após um reinício:** desde que o operador inicia um trabalho, o ecrã guarda na sua flash qual é (o seu id, a máquina, o seu nome); após um corte de energia ou um reinício segue o mesmo trabalho, a leitura seguinte do servidor diz se ainda corre, espera numa troca de ferramenta ou já terminou, e o botão cancelar deixa-o. O trabalho vive no servidor. Escrito e testado num computador; o firmware nunca correu num módulo.
* **O tipo de máquina:** `machine_kind` no ficheiro de definições (`cnc`, `laser` ou `pnp`) decide o que o ecrã pode ordenar. Só uma máquina CNC tem o botão do fuso, e a barreira recusa uma ordem de fuso num laser ou numa máquina pick and place diga o que disserem as outras definições: o ecrã nunca dispara um laser nem arranca sozinho um cabeçote pick and place.
* **A cabeça de uma máquina pick and place, só de leitura:** com `machine_kind = pnp` e uma `server_machine`, a página da máquina mostra o estado do nó da cabeça e, enquanto o EH3D-SERVER tiver `pnp_head_outputs_enabled`, o estado do doseador de pasta e a percentagem dos atuadores. O ecrã não tem nenhum botão que os ligue ou desligue. Testado apenas num computador.
* **Oito idiomas no ecrã:** os textos dos ecrãs (os separadores, os botões, as recusas da comporta e, numa máquina CNC, toda a verificação de qualidade) estão escritos em inglês, espanhol, italiano, alemão, francês, português de Portugal, chinês e japonês, nas tabelas dos cabeçalhos, com tipos de letra feitos só para os caracteres que o ecrã pode desenhar; o idioma escolhe-se numa lista com deslocamento nas definições. Os avisos e ordens por voz estão nos mesmos oito. Estes textos e tipos de letra só foram testados num computador, não no ecrã real.
* **O ecrã diz o que está mal e o que está desatualizado:** uma linha de `hmi.cfg` que não se pode usar aparece sob a barra superior (que linha, que chave e porquê) em vez de ser ignorada em silêncio, e o servidor é verificado no arranque (um aviso claro se não responder na sua porta, `18200` por predefinição). A barra superior indica ligado, sem ligação ou outro servidor, e marca como antigo o que o ecrã mostra quando o servidor não o atualiza há `stale_after_s` segundos. A confirmação conta decrescente até ao cancelamento (`confirm_timeout_ms`) e nomeia a ordem no idioma do operador; as notas da aplicação são textos nos 8 idiomas, já não literais em inglês. A versão do firmware aparece na barra de título e nas definições, e cada pedido ao servidor leva-a nos cabeçalhos `User-Agent` e `X-EH3D-Client`. `sdkconfig.defaults` define o watchdog das tarefas, a pilha da tarefa principal e a deteção de excesso de pilha, o firmware regista a pilha que resta a cada tarefa e `tools/check_firmware_defaults.py` vigia estas definições. Escrito e testado num computador; não executado num módulo.
* **Verificação de qualidade e avisos, só numa máquina CNC:** `machine_kind = cnc` acrescenta uma sexta página com o veredicto da verificação do trabalho pela câmara da cabeça de furação (OK, NÃO OK ou impossível de julgar), o que foi encontrado, o anel de LEDs, o perfil e a calibração, tudo através do EH3D-SERVER, e o ecrã diz o resultado em voz alta quando `sound_check_ok` e `sound_check_bad` estão definidos (um apito ou uma voz gravada). Um laser ou uma máquina pick and place não tem nem a página nem esses avisos, e os avisos de fim de trabalho e de troca de ferramenta funcionam em qualquer tipo de máquina. Escrito e testado num computador; não visto num ecrã real.

## 🔒 Segurança e proteção

| Ameaça | Defesa |
|---|---|
| Um toque ou uma ordem por voz que move a máquina por acidente | um movimento pede uma confirmação no ecrã com tempo limite; uma ordem por voz pede-a sempre; um sim falado só confirma com a definição `voice_confirm` ligada (desligada por omissão) |
| O ecrã começa a mover com a paragem por hardware premida | a paragem por hardware é um trinco: premida, ou solta mas por reconhecer no ecrã, recusa-se todo o movimento e toda a ordem do fuso e descarta-se o que esperava; uma paragem premida enquanto uma confirmação espera cancela-a |
| Uma máquina que não está pronta | nada se move com a ligação por armar, com a entrada de paragem por hardware por ligar (`hw_stop_required`, ligada por omissão) ou com o limite do fuso a 0 |
| Uma palavra falada tomada por uma ordem | as ordens vêm de uma lista curta e fixa por idioma, nunca de texto livre; uma palavra que só contém uma ordem (`stopwatch`) não é uma ordem; as ordens por voz estão desligadas até o operador as ligar |
| Um erro de escrita nas definições | um valor fora do intervalo ou uma chave desconhecida é assinalado e fica o valor seguro por omissão; nenhum interruptor se abre por engano |
| Um segredo no firmware ou no repositório | nada de secreto é compilado; o token é uma definição na sua partição e nunca é mostrado nem registado |

**O que não está defendido:** o ecrã não é um dispositivo de segurança e não pode cortar o acionamento da máquina; isso tem de o fazer a paragem por hardware por si. O ecrã nunca correu num módulo, por isso hoje não move nenhuma máquina: o seu cliente do EH3D-SERVER só foi testado num computador e os seus movimentos à mão só vão para o servidor com o interruptor `jog_send` (desligado de origem) e as ordens do fuso ainda não têm ligação. O reconhecimento de voz é testado como texto; o caminho real do microfone (cancelamento de eco, ruído, sotaques) não foi experimentado. Quem tiver o módulo nas mãos pode alterar o ficheiro de definições.

## 🔌 Interfaces

| Interface | O que é | Onde |
|---|---|---|
| Ficheiro de definições | `hmi.cfg` na partição `config`: linhas `chave = valor`; ver `hmi.cfg.example` e a tabela acima | `core/hmi_config.hpp` |
| Entrada de paragem por hardware | um GPIO (`HMI_HW_STOP_GPIO` no menuconfig), ligado à massa com o seu pull-up; de fábrica um contacto normalmente fechado, pelo que um fio partido conta como premido (`hw_stop_normally_open` para um normalmente aberto) | `main/board_p4.cpp` |
| Ecrã tátil | JD9365 MIPI-DSI de 800x1280 através do LVGL 9; tátil: GT911, ou GSL3680 com a tabela que fornece (docs/HARDWARE.md) | `main/module_p4.c`, `main/ui.cpp` |
| Som | codec ES8311 com amplificador de altifalante, para reproduzir; o microfone não é arrancado, ainda nada grava | `main/module_p4.c` |
| microSD | a raiz do cartão em `/sdcard`: listam-se e leem-se ficheiros de furação, fresagem, Gerber, DXF e ZIP e escrevem-se relatórios; só se aceitam nomes de ficheiro simples | `core/sdfiles.hpp`, `main/module_p4.c` |
| EH3D-SERVER | HTTP com o token de acesso: `GET /api/v1/fleet` a cada `poll_s` segundos, `POST /api/v1/machines/:id/jobs`, `POST /api/v1/jobs/:id/start`, `confirm` e `cancel` Inicia sessão como a aplicação `hmi` (`POST /api/v1/auth/login`, com `server_user` e `server_password`), renova o início de sessão no último quarto da sua vida e esquece o token perante um 401; mostra as recusas do servidor por código na língua do operador; lê `GET /api/v1/work/machines` e mostra o `detail` das máquinas dos plugins, a vermelho quando uma está bloqueada ou em alarme. `GET /api/v1/work/machines/:id/position` (CNC) Com o segundo passo ativo, o ecrã pede o código de seis algarismos num teclado (não num posto com `login_without_code`; não é possível escrever aí um código de recuperação). | `core/server_link.hpp`, `core/machine_position.hpp`, `main/server_link.cpp` |
| Definições do servidor | `GET /api/v1/settings/contract` a cada `settings_poll_s` segundos (sessão de administrador; até 1 MiB de resposta); se não se conseguir ler o contrato em direto, o ecrã mostra a cópia que traz, só de leitura; a alteração de uma de sete definições (`PUT /api/v1/settings/values`, sessão de administrador, um teclado numérico ou Ativado/Desativado e uma pergunta) está desativada por omissão (ver [docs/SETTINGS_CONTRACT.md](docs/SETTINGS_CONTRACT.md)) | `core/settings_contract.hpp`, `core/settings_page.hpp` |
| Valores em vigor sem ser administrador | `GET /api/v1/settings/values` a cada `settings_values_poll_s` segundos com o `ETag` da última resposta em `If-None-Match` (qualquer sessão, uns poucos KB e nunca mais de 16 KiB; um `304` custa uns poucos bytes); a página mostra os valores com os textos da cópia que leva, só de leitura, não guarda nenhum segredo nem caminho do computador e avisa quando o `contract_hash` do servidor não é o hash da cópia | `core/settings_values.hpp` |

## ⚙️ Configuração

Tudo o que é afinado é uma linha de `hmi.cfg` (copia `hmi.cfg.example` para a partição `config`); um valor fora do intervalo é assinalado no registo e fica o valor por omissão. Os valores abaixo são os de omissão; todos os de segurança são os prudentes.

| Definição | Omissão | Intervalo | O que faz |
|---|---|---|---|
| `language` | `en` | `en es it de fr pt zh ja` | o idioma dos ecrãs e da voz |
| `confirm_moves` | on | on / off | pede confirmação para mover: desligar só na bancada |
| `confirm_timeout_ms` | 8000 | 1000 - 60000 | quanto tempo espera uma confirmação |
| `jog_max_mm` | 20 | 1 - 200 | o movimento manual mais longo que o ecrã envia |
| `jog_send` | off | on / off | enviar ao servidor os movimentos do painel manual como movimentos da máquina (um passo de cada vez; uma seta mantida nunca é enviada) |
| `spindle_max_rpm` | 24000 | 0 - 65535 | a velocidade máxima do fuso que pede (0: nunca arranca o fuso) |
| `spindle_rpm` | 12000 | 0 - 65535 | as rotações que o botão do fuso pede (0: a velocidade do trabalho); a comporta reduz-as ao que o fuso dá |
| `spindle_over` | clip | clip / refuse | uma ordem com mais rotações do que o fuso dá: reduzida à sua velocidade máxima com aviso, ou recusada |
| `drill_format` | ask | ask / mils / inch-2.4-tz / inch-2.4-lz / metric-3.3-tz / metric-3.3-lz | o formato numérico de uma furação que não o declara; enviado como `drill_format` do trabalho. Também se escolhe nas definições do ecrã até ao arranque seguinte |
| `hw_stop_required` | on | on / off | só comanda a máquina com a entrada de paragem por hardware ligada e solta |
| `hw_stop_normally_open` | off | on / off | o botão de paragem tem um contacto normalmente aberto (de fábrica: normalmente fechado); um fio partido não é então detetado |
| `voice_orders` | off | on / off | aceita ordens por voz |
| `voice_confirm` | off | on / off | aceita um sim falado como confirmação de um movimento |
| `token` | none | 8 - 64 characters | o token de acesso ao servidor; só de escrita, nunca mostrado nem registado |
| `orientation` | `auto` | `auto landscape portrait` | vertical ou horizontal; `auto` segue a montagem do módulo |
| `poll_s` | 3 | 1 - 60 | de quanto em quanto tempo o ecrã pede a frota ao servidor |
| `server_user` | nenhum | até 64 caracteres | o nome com que o ecrã inicia sessão, como a aplicação `hmi`; sem ele usa o `token` |
| `server_password` | nenhuma | até 128 caracteres | só de escrita, nunca é mostrada nem registada; o início de sessão precisa do nome e da palavra-passe |
| `server_station_key` | nenhuma | `eh3dst_...`, até 128 caracteres | só de escrita: a chave do posto deste ecrã (o Studio regista-a em Segurança, Postos); com ela o início de sessão conta como feito na máquina, o que o servidor exige para arrancar um trabalho com `auth_start_needs_station` ligado |
| `server_timeout_s` | 15 | 1 - 120 | quanto pode demorar uma tentativa de um pedido ao servidor |
| `server_retries` | 2 | 0 - 5 | quantas tentativas mais depois de uma falha de rede; um pedido que cria algo nunca é enviado duas vezes depois de um tempo esgotado |
| `server_plain_local` | off | on / off | HTTP em claro para um nome terminado em `.local`; off: esse nome exige `server_tls` e `server_pin` |
| `server_mdns` | off | on / off | procurar o servidor na rede local; este ecrã ainda não tem resolvedor, o endereço é `server_host` |
| `stale_after_s` | 15 | 2 - 3600 | os dados mostrados são marcados como antigos quando o servidor não os atualiza há estes segundos |
| `settings_contract` | on | on / off | ler de vez em quando o contrato do servidor e mostrar as suas definições na página de definições (ler não altera nada) |
| `settings_poll_s` | 600 | 30 - 86400 | de quanto em quanto tempo o contrato é lido de novo; depois de uma falha tenta-se outra vez passado este tempo, nunca mais tarde do que cinco minutos |
| `settings_values` | on | on / off | uma sessão que não é de administrador lê a vista leve dos valores em vigor (`GET /api/v1/settings/values`) em vez de mostrar só a cópia; off: só se tenta o contrato completo |
| `settings_values_poll_s` | 30 | 5 - 3600 | de quanto em quanto tempo a vista leve é pedida; com o mesmo `ETag` o servidor responde `304` sem corpo |
| `settings_write` | off | on / off | SEGURANÇA: o ecrã pode alterar uma definição do servidor (exige também uma sessão de administrador e a chave em `settings_write_keys`) |
| `settings_write_keys` | none | até 32 nomes de chave | SEGURANÇA: as chaves que o ecrã pode alterar, entre as sete que pode enviar (`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s`, `tasks_enabled`); qualquer outra chave nunca é enviada; none = nenhuma |
| `settings_block_running` | on | on / off | SEGURANÇA: nenhuma alteração de uma definição do servidor enquanto um trabalho decorre ou espera |
| `table_width_mm` | 0 | 0 - 5000 | a largura da mesa da máquina para o aviso de uma placa que não cabe; 0 = a que o servidor indica (o curso menos o desvio) |
| `table_depth_mm` | 0 | 0 - 5000 | a profundidade da mesa; 0 = a que o servidor indica |

## 🚀 Início rápido

Precisas de um compilador C++17 e do CMake para os testes no computador, e do ESP-IDF 5.5.5 para o firmware (o alvo ESP32-P4 do módulo).

```bash
build.bat            # the host tests (Windows)  -  ./build.sh on Linux
python -I tools/ci_validate.py
```

Cada versão publicada traz as imagens do firmware compiladas no GitHub Actions (nenhuma foi gravada nem experimentada num módulo); para compilar uma, `idf.py set-target esp32p4 && idf.py build` gera a imagem e uma partição chamada `config` guarda `hmi.cfg`.

## 🧪 Testes

Os testes no computador (`build.bat` ou `./build.sh`, e depois `ctest`) são dezoito programas e passa tudo: `test_hmi` (3399 verificações) do ficheiro de definições, da comporta (a paragem passa sempre, trinco da paragem por hardware, confirmação, tempo limite e volta do relógio, regras de voz, interruptores), das ordens e avisos por voz e dos textos de ecrã em oito idiomas; e `test_workflow` (473 verificações) da orientação e do toque, dos ficheiros do cartão (tipos, nomes seguros, ordenação), do leitor de JSON, dos pedidos e respostas do servidor e do fluxo de um trabalho desde o cartão até ao fim. Mais dois programas cobrem os teclados (`test_keyboard`, 181 verificações: cada definição tem o seu teclado, os intervalos do teclado numérico são os do ficheiro de definições, as casas decimais, o sinal, as setas, o teclado completo de cada idioma, a maiúscula, os símbolos e o comprimento) e os avisos gravados (`test_notices`, 92 verificações: a definição, o ficheiro de cada idioma e género). Mais três programas: `test_machine` (55 verificações: os tipos de máquina, a recusa do fuso e a frase em cada idioma), `test_quality` (389 verificações: os pedidos, a leitura do relatório, cada achado) e `test_locales` (os textos das oito línguas: cada chave tem texto em cada uma, nada está vazio nem é demasiado longo, e todo o carácter que um texto possa desenhar está no intervalo dos tipos de letra gerados). Mais um programa, `test_status` (390 verificações: o relatório sobre `hmi.cfg`, o estado da ligação e a idade dos dados, as notas, as ordens com a contagem decrescente e a identificação do cliente). O programa `test_rack` (119 verificações) cobre a barra do trocador de ferramentas: os lugares, o encadeamento da furação e da fresagem, o pedido da segunda versão, um servidor que não encadeia, a espera pelos lugares antes de um arranque, o fim de uma etapa e as definições da barra. O programa `test_more` cobre as pequenas regras do ecrã: as línguas e as suas línguas de reserva, os ficheiros de som que um operador põe no cartão, os avisos, a memória do trabalho em curso, a rotação do painel e os ficheiros do cartão. Outro programa, `test_sim` (1824 verificações), executa o ecrã contra um servidor simulado que falha (sem resposta, uma página do router, uma recusa, um 503, uma resposta cortada), com uma tempestade de falhas com semente fixa. Outro programa, `test_session` (7896 verificações), cobre o início de sessão como a aplicação `hmi` e a sua renovação no último quarto da vida, o esquecimento do token perante um 401, as novas tentativas (um pedido que cria algo nunca é enviado duas vezes depois de um tempo esgotado), as definições de ligação, o texto dos códigos de recusa do servidor nas oito línguas das tabelas e as máquinas dos plugins com o seu detalhe. Mais um programa, `test_settings` (296442 verificações), cobre as definições do servidor: a cópia do contrato que o ecrã traz (183 definições em 18 grupos, cada uma com os seus textos em oito idiomas e um controlo que o ecrã conhece), a mesma cópia escrita como o servidor a escreve e lida de novo pelo código que lê a resposta em direto, os documentos que o ecrã não entende (só de leitura), o controlo e as verificações de cada tipo, quem pode alterar o quê (nada por omissão), os passos de uma alteração (duas vezes numa definição arriscada, uma terceira num valor que o servidor diz mais permissivo do que o recomendado, nunca por voz), as respostas do servidor por código e uma tempestade de falhas com semente fixa contra um servidor simulado. O mesmo programa cobre a vista leve dos valores em vigor: a resposta como o servidor a escreve, o `ETag` e o `304` contra um servidor simulado, o hash do contrato face à cópia, os segredos e caminhos que nunca se guardam, as respostas cortadas, demasiado longas, de outro esquema ou hostis, o papel que decide o que se lê e uma tempestade com semente fixa de papéis e falhas. Mais um programa, `test_touch` (17 verificações), cobre a tabela do controlador tátil e os seus pacotes de dados. Mais um programa, `test_screen_net`, cobre a rede do ecrã: que ligação se usa, os nomes e palavras-passe aceites, o comando `wifi` da consola, as esperas e os textos em oito idiomas. Outro, `test_parity`, cobre o que o ecrã partilha com o programa de secretária: a barra do trocador de ferramentas, o cartão do trabalho em curso, as fases de um trabalho, o painel que move a máquina à mão e as respetivas definições. O último, `test_tls_pin`, verifica a chave fixada do HTTPS com cadeias de certificados reais; só é compilado onde o mbedTLS está instalado, e a CI compila-o sempre. Ao lado, `test_server_link` executa os sockets da ligação (`main/server_link.cpp`) com substitutos do cliente HTTP; é compilado onde o `test_tls_pin` o é, e não com o MSVC.

Autoteste para o dia em que o ecrã encontra o hardware: `python tools/selftest.py` verifica `hmi.cfg.example` (ou `--cfg FICHEIRO`) com as regras do firmware e arranca um servidor de brincar na porta 18200 para confirmar que as suas respostas são as que o ecrã espera; com `--server HOST:PORTA` faz as mesmas perguntas a um servidor real usando só GET. Não envia nada ao hardware. Os seus testes correm na CI (`python -I -m unittest discover -s tools -p "test_*.py"`). Os passos manuais no ecrã estão em [docs/HARDWARE_CHECKLIST.md](docs/HARDWARE_CHECKLIST.md).

## 🏗️ Compilação e publicação

A versão vive em `eh3d.project.json` e cada versão tem a sua entrada em [CHANGELOG.md](CHANGELOG.md). `build.sh` / `build.bat` compilam e executam os testes no computador e `test.sh` / `test.bat` executam as verificações do repositório. As imagens do firmware de uma versão são compiladas pelo fluxo `firmware-build` no GitHub Actions e publicadas com o seu SHA-256 e a assinatura.

## 🩺 Resolução de problemas

| Sintoma | O que fazer |
|---|---|
| Nada se move e o ecrã diz que a paragem por hardware está premida ou por reconhecer | Solta o botão e prime o botão de reconhecer do ecrã: uma paragem que foi solta não se levanta sozinha. |
| O ecrã diz que a máquina não está armada | Nesta versão ainda não há ligação à máquina; a comporta recusa todo o movimento até uma ligação a armar. |
| O ecrã diz que a entrada de paragem por hardware não está ligada | Liga o botão de paragem ao pino definido no menuconfig (`HMI_HW_STOP_GPIO`), ou desliga `hw_stop_required` apenas na bancada. |
| Uma ordem por voz não faz nada | As ordens por voz estão desligadas por omissão: põe `voice_orders = on`. As que movem ou rodam pedem um toque no ecrã, salvo se `voice_confirm` estiver ligado. |

## 📂 Estrutura do repositório

<p align="center">
  <img src="images/repository-structure.svg" alt="Estrutura do repositório EH3D-NODE-HMI-GUI" width="100%">
</p>

<details>
<summary>Versão em texto da árvore</summary>

```text
EH3D-NODE-HMI-GUI/
├── core/
│   ├── hmi_config.hpp lang.hpp                       o ficheiro de definições e os seus valores seguros
│   ├── gate.hpp                                      a comporta: confirmação, trinco da paragem
│   ├── machine.hpp                                   o tipo de máquina
│   ├── voice.hpp                                     ordens e avisos por voz em oito idiomas
│   ├── orientation.hpp sdfiles.hpp                   vertical e horizontal, ficheiros do cartão
│   ├── server_link.hpp workflow.hpp job_memory.hpp   cliente do servidor e fluxo de um trabalho
│   ├── machine_position.hpp                          onde está uma CNC, só de leitura
│   ├── settings_contract.hpp settings_page.hpp       as definições do servidor pelo seu contrato
│   ├── settings_values.hpp                           a vista leve dos valores
│   ├── job_tools.hpp                                 as ferramentas de um ficheiro e as desligadas
│   ├── rack.hpp stage_notice.hpp                     a barra do trocador de ferramentas e o aviso de etapa
│   ├── quality.hpp                                   a verificação de qualidade e o anel de LEDs
│   ├── gsl3680.hpp                                   a tabela do tátil e os pacotes
│   ├── ui_text.hpp keyboard.hpp notices.hpp          textos, teclados e avisos
│   ├── locales.hpp locales_gen.hpp font_ranges.hpp   os oito idiomas e intervalos de letra
│   └── wav.hpp                                       as gravações e os apitos dos avisos
├── main/
│   ├── app_main.cpp                                  arranque, definições, o ciclo da comporta
│   ├── ui.cpp ui.hpp                                 os ecrãs LVGL e o botão de paragem
│   ├── fonts/                                        os tipos: do latim ao japonês
│   ├── board_p4.cpp board.hpp                        o módulo: ecrã, som, entrada de paragem
│   ├── module_p4.c module_p4.h                       os controladores de cada parte do módulo
│   ├── touch_gsl3680.cpp                             o controlador tátil GSL3680
│   ├── server_link.cpp server_link.hpp               os sockets do cliente do servidor
│   └── idf_component.yml Kconfig.projbuild           lista de componentes e pinos do menuconfig
├── tests/                                            testes no computador das definições, da comporta, da voz e dos textos de ecrã
├── locales/                                          os nomes das oito línguas
├── profiles/                                         perfis de definições de outros ecrãs, como o da Bungard
├── docs/                                             as notas de hardware e as fontes dos dois desenhos
├── tools/                                            verificação de CI, de README e ferramentas dos desenhos
├── CMakeLists.txt                                    o projeto ESP-IDF
├── partitions.csv                                    a divisão da flash com duas ranhuras
├── hmi.cfg.example                                   cada definição com o seu valor por omissão e intervalo
├── sdkconfig.defaults                                definições do ESP-IDF para o módulo ESP32-P4
├── sdkconfig.board.p4                                o perfil de placa com o Wi-Fi do módulo
├── net/                                              o rádio: nenhum, ou o ESP32-C6 (p4)
├── dependencies.lock                                 as versões exatas dos componentes
├── images/                                           banner e as imagens de Arquitetura e Estrutura do repositório
├── .github/                                          fluxos de CI e de publicação, modelos de issues e pull requests
├── build.sh build.bat                                compila e executa os testes no computador num painel em direto
├── eh3d.project.json                                 manifesto: versão, papel, maturidade e comando de compilação
├── CHANGELOG.md                                      o que mudou em cada versão
├── SECURITY.md SUPPORT.md                            como comunicar uma vulnerabilidade e onde perguntar
├── CONTRIBUTING.md CODE_OF_CONDUCT.md LICENSE        como contribuir, o código de conduta e a licença
└── bump_manifest_version.py                          utilitário de versão do manifesto
```

</details>

## 🗺️ Roteiro e limites conhecidos

**Limites conhecidos hoje**

* Nada correu num módulo: o firmware compila, mas não foi gravado nem experimentado; a temporização do painel e os comandos de arranque são os predefinidos do controlador JD9365 e podem ser precisos os deste painel.
* O ecrã só chega à máquina através de um trabalho do EH3D-SERVER; os seus movimentos à mão (movimento manual, origem, um lugar guardado) consultam a comporta e depois, só com o interruptor `jog_send` ligado (desligado de origem), vão para o servidor como movimentos da máquina, um eixo de cada vez; uma seta mantida nunca é enviada, e um movimento que falha a meio faz o ecrã esquecer onde está a cabeça. As ordens do fuso ainda não têm ligação. O cliente do servidor e o cartão nunca correram num módulo.
* Os pinos da paragem por hardware, da retroiluminação e do amplificador têm de ser verificados com o esquema da unidade. O tátil é um GT911, ou um GSL3680 com uma tabela que é o utilizador a fornecer (aqui não é distribuída); nenhum foi experimentado num módulo.
* O reconhecedor de voz e o altifalante ainda não estão no firmware; as ordens e avisos são testados como texto.
* A lógica dos programas de secretária (formatos, controlador, frota) não é reutilizada: os ecrãs seguem o programa de secretária, mas as regras são reescritas em C++.

**A seguir**

* Compilar o firmware e arrancar o módulo: ecrã, tátil e som.
* Escrever a ligação ao EH3D-SERVER e ao nó, e preencher os outros separadores dos ecrãs.
* Juntar o reconhecedor de voz e o altifalante e experimentá-los com cancelamento de eco.
* Ligar um botão de paragem real e experimentar o trinco numa máquina.

## 🌍 Idiomas

O README e os textos existem em inglês, espanhol, francês, italiano, alemão, chinês, japonês e português europeu.

## 🔗 Projetos relacionados

* [EH3D-DRILLPRO](https://github.com/JuanenRac/EH3D-DRILLPRO): o programa de secretária que os ecrãs seguem
* [EH3D-ROUTEPRO](https://github.com/JuanenRac/EH3D-ROUTEPRO): o programa de fresagem; partilha o ficheiro de máquina e a biblioteca do protocolo
* [EH3D-SERVER](https://github.com/JuanenRac/EH3D-SERVER): o centro da família: executa os trabalhos de cada cliente
* [EH3D-NODE-BUNGARD](https://github.com/JuanenRac/EH3D-NODE-BUNGARD): o nó da porta série da unidade de controlo da máquina
* [EH3D-COMMON](https://github.com/JuanenRac/EH3D-COMMON): as partes comuns da família (formatos, controlador, frota, temas)

## 📚 Documentação

* As definições: `hmi.cfg.example` lista cada chave com o seu valor por omissão e o intervalo.
* O hardware: os pinos do módulo e as notas que acompanham a demo do fabricante, em `docs/HARDWARE.md`.
* As definições do servidor no ecrã, o que pode alterar e o que nunca faz: `docs/SETTINGS_CONTRACT.md`.
* [Registo de alterações](CHANGELOG.md)

## 🤝 Contribuir e comunidade

* Antes de um pull request executa os testes no computador (`./build.sh` ou `build.bat`) e `python -I tools/ci_validate.py`: tudo tem de passar. Vê [CONTRIBUTING.md](CONTRIBUTING.md) e o [código de conduta](CODE_OF_CONDUCT.md).
* O README existe em oito idiomas: uma alteração do texto faz-se nos oito ficheiros, e os dois desenhos saem de `docs/architecture.json` e `docs/structure.json` com `tools/make_architecture.py` e `tools/make_structure.py`.
* Nada que permita ao ecrã mover uma máquina muda sem um teste da comporta que o cubra e uma nota do que foi observado em hardware.
* Comunica uma vulnerabilidade em privado: [SECURITY.md](SECURITY.md). Perguntas, ideias e relatórios: electrohobby3d@gmail.com ([SUPPORT.md](SUPPORT.md)).

## 👤 AUTOR

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 📜 LICENÇA

Software: GPL-3.0-or-later. Ver [LICENSE](LICENSE). Os projetos de hardware da suite usam a CERN OHL-S.
