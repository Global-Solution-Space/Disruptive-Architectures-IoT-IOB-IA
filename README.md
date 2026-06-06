# Terra Nova IoT - Estacao de Telemetria Agricola

> Global Solution FIAP 2026/1 - Disruptive Architectures: IoT, IoB & Generative IA

Prototipo autonomo de Internet das Coisas para monitoramento climatologico e hidrico em ambiente agricola. O projeto roda sozinho no ESP32, simulado no Wokwi, com leitura de sensores, controle de atuadores, display OLED e dashboard web embarcado no proprio firmware.

Este modulo nao depende de aplicativo mobile, backend externo, banco de dados, cloud ou outro sistema. Toda a logica de controle acontece localmente no ESP32.

---

## Links da Entrega

| Recurso | Link |
| --- | --- |
| Repositorio GitHub | [Link Repositório](https://github.com/Global-Solution-Space/Disruptive-Architectures-IoT-IOB-IA) |
| Video de apresentacao | [Link Vídeo](https://www.youtube.com/watch?v=dQw4w9WgXcQ) |

---

## Integrantes

| Nome | RM | Turma | GitHub | LinkedIn |
| --- | ---: | --- | --- | --- |
| Enzo Okuizumi | 561432 | 2TDSPG | [EnzoOkuizumiFiap](https://github.com/EnzoOkuizumiFiap) | [Enzo Okuizumi](https://www.linkedin.com/in/enzo-okuizumi-b60292256/) |
| Lucas Barros Gouveia | 566422 | 2TDSPG | [LuzBGouveia](https://github.com/LuzBGouveia) | [Lucas Barros Gouveia](https://www.linkedin.com/in/lucas-barros-gouveia-09b147355/) |
| Milton Marcelino | 564836 | 2TDSPG | [MiltonMarcelino](https://github.com/MiltonMarcelino) | [Milton Marcelino](http://linkedin.com/in/milton-marcelino-250298142) |
| Luna de Carvalho Guimaraes | 562290 | 2TDSPG | [lunaguima](https://github.com/lunaguima) | [Luna M. Guimaraes](https://www.linkedin.com/in/luna-m-guimar%C3%A3es-1850ab173/) |
| Gustavo Okada | 563428 | 2TDSPG | [Gdev3356](https://github.com/Gdev3356) | [Gustavo Okada](https://www.linkedin.com/in/gustavo-okada-53a3b8359/) |


---

## Objetivo da Solucao

O Terra Nova IoT simula uma estacao de borda capaz de:

- Ler temperatura e umidade do ar com DHT22.
- Simular a umidade do solo periodicamente no proprio firmware, com faixa de 0% a 150%.
- Usar o potenciometro como intensidade manual da bomba de irrigacao.
- Considerar a faixa de 45% a 55% como ponto ideal de irrigacao para manter o solo estavel.
- Separar os LEDs: o LED de irrigacao mostra o estado do solo e o LED TEMP mostra o estado da temperatura.
- Mostrar dados locais no display OLED.
- Servir um dashboard web diretamente pelo ESP32 para acompanhar e controlar o proprio dispositivo.

---

## Hardware e Simulacao

| Componente | Tipo | Funcao |
| --- | --- | --- |
| ESP32 DevKit-C V4 | Microcontrolador | Processamento, Wi-Fi e WebServer local |
| DHT22 | Entrada 1 | Temperatura e umidade do ar |
| Potenciometro | Entrada 2 | Comando manual da bomba de irrigacao |
| Push Button | Controle local | Alterna paginas do OLED |
| RGB LED Irrigacao | Saida 1 | Indica estado do solo |
| RGB LED TEMP | Saida 2 | Indica estado da temperatura |
| OLED SSD1306 I2C 128x64 | Interface local | Exibe telemetria, atuadores, rede e alerta |

### Pinagem

| Pino ESP32 | Componente | Descricao |
| --- | --- | --- |
| GPIO 23 | DHT22 DATA | Temperatura e umidade do ar |
| GPIO 35 | Potenciometro SIG | Comando manual da bomba |
| GPIO 16 | Push Button | Alterna paginas do OLED com `INPUT_PULLUP` |
| GPIO 12 | RGB Irrigacao R | Canal vermelho |
| GPIO 14 | RGB Irrigacao G | Canal verde |
| GPIO 27 | RGB Irrigacao B | Canal azul |
| GPIO 26 | RGB TEMP R | Canal vermelho |
| GPIO 25 | RGB TEMP G | Canal verde |
| GPIO 33 | RGB TEMP B | Canal azul |
| GPIO 5 | OLED SDA | I2C Data |
| GPIO 17 | OLED SCL | I2C Clock |

Os LEDs RGB do diagrama estao configurados como catodo comum. Portanto, no firmware, `HIGH` liga o canal e `LOW` desliga.

---

## Logica de Controle Local

O controle e autonomo e roda diretamente no ESP32.

### Irrigacao

| Condicao | Acao |
| --- | --- |
| Potenciometro `0%` | Bomba desligada e solo perde umidade |
| Potenciometro entre `1%` e `44%` | Bomba ligada, mas irrigacao insuficiente; solo ainda tende a perder umidade |
| Potenciometro entre `45%` e `55%` | Faixa ideal; solo tende a ficar estavel |
| Potenciometro entre `56%` e `100%` | Bomba ligada com excesso progressivo; solo ganha umidade |

A umidade do solo nao vem mais do potenciometro. Ela e simulada pelo firmware a cada 10 segundos de acordo com a intensidade da bomba: abaixo de 45% a irrigacao e fraca, entre 45% e 55% fica equilibrada e acima de 55% passa a aumentar a umidade. Se a irrigacao continuar forte por tempo demais, o solo pode ultrapassar 100% e chegar ate 150%, indicando excesso de agua.

No LED RGB de irrigacao, o foco e o estado do solo:

| Estado | LED |
| --- | --- |
| Solo abaixo do minimo | Vermelho ligado |
| Solo dentro da faixa ideal | Verde ligado |
| Solo acima do maximo | Azul ligado |

### Temperatura

| Condicao | Mensagem |
| --- | --- |
| `temperature > temp_max_threshold` | `CRITICO: TEMP ALTA!` |
| `temperature < temp_min_threshold` | `CRITICO: TEMP BAIXA!` |
| Temperatura dentro da faixa | `Temp OK` |

No LED RGB TEMP:

| Estado | LED |
| --- | --- |
| Temperatura acima do maximo | Vermelho ligado |
| Temperatura abaixo do minimo | Azul ligado |
| Temperatura dentro da faixa | Verde ligado |
| Modo `OFF` pelo dashboard | LED apagado |

---

## Display OLED

O botao fisico alterna entre 3 paginas:

**Pagina 1 - Telemetria**

```txt
== TERRA NOVA IoT ==

27.3C
65%Ar
Solo: 42.8%
Bomba: 0%
```

**Pagina 2 - Atuadores**

```txt
== ATUADORES ==

Bomba : DESLIG.
Modo  : MANUAL
Pot   : 0%

Temp  : OK
Modo  : AUTO
```

**Pagina 3 - Rede e Alerta**

```txt
== REDE & ALERTA ==

192.168.1.50
Port: 80

Status: OK
```

---

## Dashboard Web Embarcado

O dashboard e servido pelo proprio ESP32 em `GET /`. Ele nao e um frontend separado do projeto e nao integra com outro sistema.

Funcionalidades:

| Recurso | Descricao |
| --- | --- |
| Cards de telemetria | Temperatura, umidade do ar e umidade do solo |
| Grafico | Historico suavizado de temperatura e solo, atualizado a cada 10s |
| Alertas | Banner visual quando `alert_active` esta ativo |
| Atuadores | Bomba por intensidade no potenciometro e LED TEMP em `AUTO`, `ON` e `OFF` |
| Limiares | Ajuste de faixas minima e maxima de temperatura e solo |
| OLED | Troca remota da pagina exibida no display |
| Logs | Ultimos eventos registrados pelo ESP32 |

### Endpoints locais

Os endpoints abaixo sao usados pelo dashboard embarcado:

| Metodo | Rota | Uso |
| --- | --- | --- |
| `GET` | `/` | Serve o dashboard HTML |
| `GET` | `/api/status` | Retorna telemetria e estado atual |
| `POST` | `/api/config` | Atualiza limiares, modo do LED TEMP e pagina OLED |
| `POST` | `/api/actuators` | Controle alternativo do LED TEMP |

Esses endpoints sao parte do proprio dispositivo. Nao ha integracao planejada com app, backend, banco de dados ou cloud.

---

## Como Executar no Wokwi

1. Abra o projeto no Wokwi.
2. Confira os arquivos:
   - `sketch.ino`
   - `html_page.h`
   - `diagram.json`
   - `libraries.txt`
   - `wokwi.toml`
3. Clique em **Play**.
4. Aguarde o ESP32 conectar ao `Wokwi-GUEST`.
5. Use a URL encaminhada pelo Wokwi para abrir o dashboard local do ESP32.

Durante a simulacao:

- Gire o potenciometro para comandar a intensidade da bomba manualmente.
- Use a faixa de 45% a 55% como referencia ideal; abaixo disso o solo tende a secar, acima disso tende a ganhar umidade.
- Observe a umidade do solo variar a cada 10 segundos e chegar ate 150% quando ha excesso de irrigacao.
- Edite temperatura e umidade no DHT22 pelos controles do Wokwi.
- Use o botao fisico para alternar o OLED.
- Use o dashboard para controlar modos e limiares.

---

## Estrutura do Repositorio

```txt
Disruptive-Architectures-IoT-IOB-IA/
├── README.md
├── .gitignore
└── sketch/
    ├── sketch.ino
    ├── html_page.h
    ├── diagram.json
    ├── libraries.txt
    └── wokwi.toml
```

---

## Bibliotecas Utilizadas

| Biblioteca | Uso |
| --- | --- |
| `WiFi.h` | Conexao Wi-Fi no ESP32 |
| `WebServer.h` | Servidor HTTP local |
| `ArduinoJson` | JSON dos endpoints locais |
| `DHT sensor library` | Leitura do DHT22 |
| `Adafruit GFX Library` | Base grafica do OLED |
| `Adafruit SSD1306` | Controle do display OLED |


--- 

## Imagens do Projeto Rodando!!

### Estrutura Wokwi
![Imagem 01](./docs/estrutura-wokwi.png)

### Tela Web
![Imagem 01](./docs/tela-web.png)
