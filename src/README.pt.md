# O código

[English](README.md) · **Português**

Isto compila para **uma só .dll**. O nome do ficheiro escolhe o que liga: `Radar-Tools.dll` liga quase tudo ao mesmo tempo, `Runway-Sequence.dll` liga só as fitas da torre, e assim por diante. Por isso o código é o mesmo em todos os projetos.

## Pôr no package de uma vACC

Tudo num só ficheiro, sem instalador: [Radar-Tools-codigo.zip](https://github.com/pmlgdfp/Radar-Tools/raw/main/download/Radar-Tools-codigo.zip). Traz a `Radar-Tools.dll`, que é a única coisa que é preciso pôr no package, e este código. O nome da .dll não pode mudar. As linhas para as definições do TopSky e do Ground Radar estão no [README](https://github.com/pmlgdfp/Radar-Tools/blob/main/README.pt.md#linhas-das-definições).

## Compilar

1. Python 3 com `pip install ziglang`.
2. O ficheiro `EuroScopePlugIn.h` (ficheiros de desenvolvimento de plugins do EuroScope) na pasta `src/inc`.
3. `bash src/build.sh Radar-Tools`

## Onde está cada coisa

O principal é o [`lpfr.cpp`](lpfr.cpp): junta as partes todas e recebe os cliques, os comandos e os desenhos do EuroScope. O `rt.cpp` tem as funções de base que normalmente vêm com o compilador, e a pasta `lib` diz que funções do EuroScope e do Windows são usadas.

### Base

| Ficheiro | O que é |
|---|---|
| [`core/parts.h`](core/parts.h) | O nome da .dll escolhe as partes que ligam. A tabela dos nomes está aqui. |
| [`core/globals.h`](core/globals.h) | Dados comuns e a lógica da Lost List. |
| [`core/win32.h`](core/win32.h) | As declarações do Windows que o plugin usa. |
| [`core/version.h`](core/version.h) | Se houver uma versão mais nova na mesma pasta, abre essa. |
| [`core/window_positions.h`](core/window_positions.h) | Guarda a posição e o tamanho das janelas. |
| [`core/window_style.h`](core/window_style.h) | O aspeto das janelas: barra de título, molduras e barra de deslocar. |
| [`core/topsky_hooks.h`](core/topsky_hooks.h) | Ligações ao TopSky e ao Ground Radar, sem mexer nos ficheiros deles. |
| [`core/aircraft_speed.h`](core/aircraft_speed.h) | Calcula a velocidade indicada, o Mach e a pressão que o piloto tem posta. |
| [`core/primary_frequency.h`](core/primary_frequency.h) | Ao ligar, marca a frequência da posição como primária. |
| [`core/shared_values.h`](core/shared_values.h) | Passa as mudanças aos outros controladores que têm o plugin. |
| [`core/export.h`](core/export.h) | Escreve os dados que os programas à parte mostram. |
| [`core/local_server.h`](core/local_server.h) | Ouve as ordens desses programas. Só neste computador (127.0.0.1). |

### Rato e teclado

| Ficheiro | O que é |
|---|---|
| [`controls/mouse.h`](controls/mouse.h) | Aproximar, arrastar o mapa e abrir o Radar Menu com o rato. |
| [`controls/list_wheel.h`](controls/list_wheel.h) | A roda do rato anda nas listas abertas do EuroScope. |
| [`controls/keys.h`](controls/keys.h) | As teclas F como num teclado de radar. |

### Listas

| Ficheiro | O que é |
|---|---|
| [`lists/list_style.h`](lists/list_style.h) | O desenho e os menus das listas. |
| [`lists/list_windows.h`](lists/list_windows.h) | Departure List, Uncontrolled List, Traffic Management List, Lost List, relógio e Extended Label. |
| [`lists/auto_clearance.h`](lists/auto_clearance.h) | Squawk e nível já dados às partidas. |

### Aviões e etiquetas

| Ficheiro | O que é |
|---|---|
| [`labels/aircraft.h`](labels/aircraft.h) | Tudo o que a etiqueta e a Extended Label mostram de um avião. |
| [`labels/label_layout.h`](labels/label_layout.h) | Os espaços e as setas da etiqueta. |
| [`labels/always_callsign.h`](labels/always_callsign.h) | O indicativo sempre à vista. |
| [`labels/callsign_star.h`](labels/callsign_star.h) | Tira o * que aparece a seguir ao indicativo. |
| [`labels/entry_triangle.h`](labels/entry_triangle.h) | O triângulo a seguir ao nível: por onde o voo entra no setor. |
| [`labels/level_fields.h`](labels/level_fields.h) | Põe esse triângulo nos campos de nível da etiqueta. |
| [`labels/cpdlc_state.h`](labels/cpdlc_state.h) | Quem está ligado por CPDLC. |
| [`labels/cpdlc_frame.h`](labels/cpdlc_frame.h) | A moldura do CPDLC à volta do indicativo. |

### Aviões fora do alcance

| Ficheiro | O que é |
|---|---|
| [`traffic/beyond_range.h`](traffic/beyond_range.h) | Os aviões que o EuroScope já não vê, a partir dos dados públicos da rede. |
| [`traffic/drawing.h`](traffic/drawing.h) | O desenho desses aviões. |
| [`traffic/landed.h`](traffic/landed.h) | Quando uma chegada aterra, passa-a ao GND ou deixa de a seguir. |

### Rotas

| Ficheiro | O que é |
|---|---|
| [`routes/prediction.h`](routes/prediction.h) | A rota prevista, com vetores e diretos. |
| [`routes/vectors.h`](routes/vectors.h) | Os vetores desenhados com o rato. |
| [`routes/directs.h`](routes/directs.h) | Para que ponto vai cada avião de direto. |
| [`routes/star_points.h`](routes/star_points.h) | Os pontos da STAR, lidos do ficheiro de sector. |
| [`routes/route.h`](routes/route.h) | A rota e o plano de voo dos aviões fora do alcance. |
| [`routes/vfr.h`](routes/vfr.h) | A rota dos VFR pelos pontos de reporte. |

### Mapas

| Ficheiro | O que é |
|---|---|
| [`map/second_radar.h`](map/second_radar.h) | A janela do segundo radar. |
| [`map/topsky_map.h`](map/topsky_map.h) | Lê os mapas do TopSky e o sector para os desenhar no segundo radar. |
| [`map/app_window.h`](map/app_window.h) | A janela APP, no radar de solo. |
| [`map/app_menus.h`](map/app_menus.h) | Os menus das etiquetas dessa janela. |
| [`map/area_numbers.h`](map/area_numbers.h) | Os números das áreas crescem com o zoom. |

### Torre e solo

| Ficheiro | O que é |
|---|---|
| [`tower/sequence.h`](tower/sequence.h) | As regras das fitas: quem entra, quando sai e por que ordem. |
| [`tower/rwy_sequence.h`](tower/rwy_sequence.h) | A janela RWY Sequence. |
| [`tower/line_up_behind.h`](tower/line_up_behind.h) | Line up behind: a partida que espera que a chegada (ou a partida) da frente passe. |
| [`tower/ground_states.h`](tower/ground_states.h) | As calhas e os estados do Ground Radar: LINE UP, TAXI e TAKE OFF, que ele usa nos avisos de pista. |
| [`tower/stand_for_all.h`](tower/stand_for_all.h) | A stand de um voo que outro controlador tem assumido tambem se pode mudar. |
| [`tower/dep_sequence.h`](tower/dep_sequence.h) | As regras da DEP Sequence. |
| [`tower/dep_sequence_window.h`](tower/dep_sequence_window.h) | A janela DEP Sequence. |
| [`tower/sid_menu.h`](tower/sid_menu.h) | A lista que abre ao clicar na SID de uma calha: as SID da pista, RWY HDG e a rota. |
| [`tower/runway_state.h`](tower/runway_state.h) | Quem está na pista. |
| [`tower/ctot_network.h`](tower/ctot_network.h) | O CTOT da rede (vIFF), de minuto a minuto. |
| [`tower/strip_areas.h`](tower/strip_areas.h) | Quem mexe em que calhas: a GND em baixo, a TWR em cima. |
| [`tower/strip_letter.h`](tower/strip_letter.h) | A casa para escrever uma letra na fita. |
| [`tower/strip_sync.h`](tower/strip_sync.h) | As fitas iguais em todos os controladores. |
| [`tower/dep_arr_list.h`](tower/dep_arr_list.h) | A DEP / ARR List. |
| [`tower/window_fit.h`](tower/window_fit.h) | Arruma as janelas sem taparem o mapa. |
| [`tower/slots.h`](tower/slots.h) | Os slots de descolagem (CTOT) de Faro. |

### Outras janelas

| Ficheiro | O que é |
|---|---|
| [`windows/messages.h`](windows/messages.h) | Junta as mensagens de texto todas. |
| [`windows/message_window.h`](windows/message_window.h) | A Message Window. |
| [`windows/weather.h`](windows/weather.h) | METAR e TAF: de onde vêm e quando mudam. |
| [`windows/metar_notam_boxes.h`](windows/metar_notam_boxes.h) | As caixas do METAR e dos NOTAM. |
| [`windows/notams.h`](windows/notams.h) | Os NOTAM dos aeroportos. |
| [`windows/atis.h`](windows/atis.h) | O texto do ATIS. |
| [`windows/atis_window.h`](windows/atis_window.h) | A janela do ATIS. |
| [`windows/full_screen.h`](windows/full_screen.h) | O ecrã inteiro e a barra de mensagens de baixo. |
| [`windows/sensors.h`](windows/sensors.h) | Os sensores da Sensor Status. |

### Avisos

| Ficheiro | O que é |
|---|---|
| [`alerts/conflict.h`](alerts/conflict.h) | Mostra o alerta de conflito do TopSky na etiqueta. |
| [`alerts/conflict_all.h`](alerts/conflict_all.h) | Calcula o alerta para os aviões que o TopSky não vê. |

### Ficheiros e definições

| Ficheiro | O que é |
|---|---|
| [`setup/vacc_files.h`](setup/vacc_files.h) | As linhas que algumas partes juntam aos ficheiros da vACC. Guarda uma cópia antes. |
| [`setup/lpfr_tma.h`](setup/lpfr_tma.h) | A posição LPFR_U_APP (Faro TMA). Só no LPFR-TMA.dll e no pacote completo. |
| [`setup/first_run.h`](setup/first_run.h) | Prepara os ficheiros de Faro. Só no pacote completo. |
| [`setup/startup.h`](setup/startup.h) | Deixa os perfis iguais. Só no pacote completo. |
| [`setup/rename.h`](setup/rename.h) | Troca o nome antigo do plugin nas definições. |
| [`setup/map_updates.h`](setup/map_updates.h) | Avisa quando a vACC muda os mapas do chão. |

### Letras e dados

| Ficheiro | O que é |
|---|---|
| [`data/font_labels.h`](data/font_labels.h) | A letra das etiquetas. |
| [`data/font_windows.h`](data/font_windows.h) | A letra das janelas. |
| [`data/font_lists.h`](data/font_lists.h) | A letra das listas. |
| [`data/font_areas.h`](data/font_areas.h) | A letra dos números das áreas. |
| [`data/font_areas_zoom.h`](data/font_areas_zoom.h) | A mesma letra em vários tamanhos. |
| [`data/elevations.h`](data/elevations.h) | A altitude dos aeroportos. |
| [`data/app_map.h`](data/app_map.h) | A costa e o CTR da janela APP. |
