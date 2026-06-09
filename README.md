# Terra Nova IoT - Estação de Telemetria Agrícola

> Global Solution FIAP 2026/1 - Disruptive Architectures: IoT, IoB & Generative IA

Protótipo autônomo de Internet das Coisas para monitoramento climatológico e hídrico em ambiente agrícola. O projeto roda em um ESP32 simulado no Wokwi, com leitura de sensores, controle local, atuadores RGB, display OLED, Wi-Fi, API REST e dashboard web servido pelo próprio firmware.

O módulo é independente: não depende de aplicativo mobile, backend externo, banco de dados, cloud ou broker MQTT. Toda a lógica de telemetria, controle e visualização acontece localmente no ESP32.

---

## Links da Entrega

| Recurso | Link |
| --- | --- |
| Repositório GitHub | [Global-Solution-Space/Disruptive-Architectures-IoT-IOB-IA](https://github.com/Global-Solution-Space/Disruptive-Architectures-IoT-IOB-IA) |
| Vídeo de apresentação | [Link Vídeo](https://www.youtube.com/watch?v=MfgiJDWYwns) |

---

## Integrantes

| Nome | RM | Turma | GitHub | LinkedIn |
| --- | ---: | --- | --- | --- |
| Enzo Okuizumi | 561432 | 2TDSPG | [EnzoOkuizumiFiap](https://github.com/EnzoOkuizumiFiap) | [Enzo Okuizumi](https://www.linkedin.com/in/enzo-okuizumi-b60292256/) |
| Lucas Barros Gouveia | 566422 | 2TDSPG | [LuzBGouveia](https://github.com/LuzBGouveia) | [Lucas Barros Gouveia](https://www.linkedin.com/in/lucas-barros-gouveia-09b147355/) |
| Milton Marcelino | 564836 | 2TDSPG | [MiltonMarcelino](https://github.com/MiltonMarcelino) | [Milton Marcelino](http://linkedin.com/in/milton-marcelino-250298142) |
| Luna de Carvalho Guimarães | 562290 | 2TDSPG | [lunaguima](https://github.com/lunaguima) | [Luna M. Guimarães](https://www.linkedin.com/in/luna-m-guimar%C3%A3es-1850ab173/) |
| Gustavo Okada | 563428 | 2TDSPG | [Gdev3356](https://github.com/Gdev3356) | [Gustavo Okada](https://www.linkedin.com/in/gustavo-okada-53a3b8359/) |

---

## Objetivo da Solução

O Terra Nova IoT simula uma estação de borda capaz de:

- Ler temperatura e umidade do ar com DHT22.
- Simular umidade do solo no firmware, com faixa de 0% a 150%.
- Usar o potenciômetro como intensidade manual da bomba de irrigação.
- Considerar a faixa de 45% a 55% como ponto ideal de irrigação.
- Separar os LEDs por domínio:
  - LED Irrigação: estado do solo.
  - LED TEMP: estado da temperatura.
- Exibir telemetria, atuadores e rede em OLED local.
- Servir dashboard web e API REST pelo próprio ESP32.

---

## Hardware e Pinagem

| Componente | Tipo | Função |
| --- | --- | --- |
| ESP32 DevKit-C V4 | Microcontrolador | Processamento, Wi-Fi e WebServer |
| DHT22 | Entrada 1 | Temperatura e umidade do ar |
| Potenciômetro | Entrada 2 | Intensidade manual da bomba |
| Push Button | Entrada extra | Alterna páginas do OLED |
| RGB LED Irrigação | Saída 1 | Estado do solo |
| RGB LED TEMP | Saída 2 | Estado da temperatura |
| OLED SSD1306 I2C 128x64 | Interface local | Telemetria e status |

| Pino ESP32 | Componente | Descrição |
| --- | --- | --- |
| GPIO 23 | DHT22 DATA | Temperatura e umidade do ar |
| GPIO 35 | Potenciômetro SIG | Intensidade da bomba |
| GPIO 16 | Push Button | Alterna páginas do OLED com `INPUT_PULLUP` |
| GPIO 12 | RGB Irrigação R | Canal vermelho |
| GPIO 14 | RGB Irrigação G | Canal verde |
| GPIO 27 | RGB Irrigação B | Canal azul |
| GPIO 26 | RGB TEMP R | Canal vermelho |
| GPIO 25 | RGB TEMP G | Canal verde |
| GPIO 33 | RGB TEMP B | Canal azul |
| GPIO 5 | OLED SDA | I2C Data |
| GPIO 17 | OLED SCL | I2C Clock |


---

## Lógica Local

### Irrigação e solo

O potenciômetro representa a intensidade manual da bomba. A umidade do solo não vem do potenciômetro; ela é simulada pelo firmware a cada 10 segundos.

| Potenciômetro | Efeito |
| --- | --- |
| `0%` | Bomba desligada; solo perde umidade |
| `1%` a `44%` | Bomba ligada, mas irrigação insuficiente; solo ainda tende a secar |
| `45%` a `55%` | Faixa ideal; solo tende a ficar estável |
| `56%` a `100%` | Irrigação forte; solo ganha umidade |

Se a irrigação ficar forte por tempo demais, o solo pode ultrapassar 100% e chegar a 150%, representando excesso de água.

### LED Irrigação

| Estado do solo | LED |
| --- | --- |
| Abaixo do mínimo | Vermelho |
| Dentro da faixa ideal | Verde |
| Acima do máximo | Azul |

### Temperatura e LED TEMP

| Condição | Mensagem |
| --- | --- |
| `temperature > temp_max_threshold` | `CRITICO: TEMP ALTA!` |
| `temperature < temp_min_threshold` | `CRITICO: TEMP BAIXA!` |
| Temperatura dentro da faixa | `Temp OK` |

| Estado da temperatura | LED TEMP |
| --- | --- |
| Acima do máximo | Vermelho |
| Abaixo do mínimo | Azul |
| Dentro da faixa ideal | Verde |
| Modo `OFF` pelo dashboard | Apagado |

---

## Imagens do Projeto

### Estrutura Wokwi

![Estrutura Wokwi](./docs/estrutura-wokwi.png)

### Tela Web

![Tela Web](./docs/tela-web.png)

---

## OLED Local

O botão físico alterna entre 3 páginas:

**Página 1 - Telemetria**

```txt
== TERRA NOVA IoT ==

27.3C
65%Ar
Solo: 42.8%
Bomba: 50%
```

**Página 2 - Atuadores**

```txt
== ATUADORES ==

Bomba : LIGADA
Modo  : MANUAL
Potenc: 50%

Temp  : OK
Modo  : AUTO
```

**Página 3 - Rede e alerta**

```txt
== REDE & ALERTA ==

10.13.37.2
Port: 80

Status: OK
```

---

## Dashboard Web

O dashboard é servido pelo próprio ESP32 em:

```txt
GET /
```

No Wokwi, use o port forwarding local:

```txt
http://127.0.0.2:8180/
```

Funcionalidades principais:

| Recurso | Descrição |
| --- | --- |
| Cards de telemetria | Temperatura, umidade do ar e umidade do solo |
| Gráfico | Histórico de temperatura e solo, com amostras a cada 10s |
| Banner de alerta | Mostra `alert_message` quando há alerta ativo |
| Atuadores | Status da bomba e controle do LED TEMP |
| Limiares | Ajuste de faixas mínima e máxima de temperatura e solo |
| OLED | Troca remota da página exibida |
| Logs | Últimos eventos registrados no ESP32 |

---

## API REST

Durante a simulação no Wokwi, use esta base URL no navegador ou Postman:

```txt
http://127.0.0.2:8180
```

Não use o IP interno impresso pelo ESP32, como `10.13.37.2`, porque ele pertence à rede simulada do Wokwi. Para o computador local, o acesso correto é pelo encaminhamento `127.0.0.2:8180`.

### `GET /api/status`

Retorna telemetria, estado dos atuadores, limiares e logs.

```txt
GET http://127.0.0.2:8180/api/status
```

Campos principais da resposta:

| Campo | Descrição |
| --- | --- |
| `temperature` | Temperatura do ar em graus Celsius |
| `humidity` | Umidade relativa do ar em porcentagem |
| `moisture` | Umidade do solo simulada, de 0% a 150% |
| `pump_command` | Intensidade da bomba lida no potenciômetro |
| `irrigation_active` | `true` quando a bomba está ligada |
| `soil_alert_active` | `true` quando o solo está fora da faixa |
| `temp_alert_active` | `true` quando a temperatura está fora da faixa ou forçada |
| `alert_message` | Mensagem consolidada de alerta |
| `logs` | Últimos eventos registrados |

### `POST /api/config`

Atualiza limiares, modo do LED TEMP e página do OLED.

```txt
POST http://127.0.0.2:8180/api/config
Content-Type: application/json
```

Exemplo de body:

```json
{
  "temp_min_threshold": 5,
  "temp_max_threshold": 35,
  "moisture_min_threshold": 30,
  "moisture_max_threshold": 85,
  "alert_mode": "AUTO",
  "oled_page": 0
}
```

Valores aceitos:

| Campo | Valores |
| --- | --- |
| `temp_min_threshold` | -10 a 80 |
| `temp_max_threshold` | -10 a 80 |
| `moisture_min_threshold` | 0 a 150 |
| `moisture_max_threshold` | 0 a 150 |
| `alert_mode` | `AUTO`, `ON`, `OFF` |
| `oled_page` | `0`, `1`, `2` |

### `POST /api/actuators`

Controle alternativo do LED TEMP. A bomba não é controlada por API; ela depende do potenciômetro.

```txt
POST http://127.0.0.2:8180/api/actuators
Content-Type: application/json
```

Exemplo de body:

```json
{
  "alert": "AUTO"
}
```

---

## Como Executar no Wokwi

1. Abra o projeto no Wokwi.
2. Confira os arquivos do sketch:
   - `sketch.ino`
   - `html_page.h`
   - `diagram.json`
   - `libraries.txt`
   - `wokwi.toml`
3. Clique em **Play**.
4. Aguarde o ESP32 conectar ao `Wokwi-GUEST`.
5. Acesse:

```txt
http://127.0.0.2:8180/
```

Para testar no Postman:

```txt
GET http://127.0.0.2:8180/api/status
```

Durante a simulação:

- Gire o potenciômetro para comandar a intensidade da bomba.
- Use 45% a 55% como faixa ideal.
- Abaixo de 45%, o solo tende a secar.
- Acima de 55%, o solo tende a ganhar umidade.
- Edite temperatura e umidade do ar no DHT22 pelos controles do Wokwi.
- Use o botão físico para alternar o OLED.
- Use o dashboard para configurar limiares, LED TEMP e página OLED.

---

## Estrutura do Repositório

```txt
Disruptive-Architectures-IoT-IOB-IA/
├── README.md
├── .gitignore
├── docs/
|   ├── estrutura-wokwi.png
|   └── tela-web.png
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
| `WiFi.h` | Conexão Wi-Fi no ESP32 |
| `WebServer.h` | Servidor HTTP local |
| `ArduinoJson` | JSON dos endpoints locais |
| `DHT sensor library` | Leitura do DHT22 |
| `Adafruit GFX Library` | Base gráfica do OLED |
| `Adafruit SSD1306` | Controle do display OLED |
