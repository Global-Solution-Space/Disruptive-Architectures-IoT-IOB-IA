# Terra Nova IoT — Estação de Telemetria Agrícola

> Global Solution FIAP 2026/1 — Disruptive Architectures: IoT, IoB & Generative IA

Protótipo funcional de Internet das Coisas para monitoramento climatológico e hídrico de talhões agrícolas, integrado ao ecossistema **Terra Nova** de precisão rural. Implementado com **ESP32** e simulado no **Wokwi**.

<p>
  <img src="https://img.shields.io/badge/ESP32-IoT-000000?logo=espressif&logoColor=white" alt="ESP32" />
  <img src="https://img.shields.io/badge/Simulação-Wokwi-5865F2" alt="Wokwi" />
  <img src="https://img.shields.io/badge/Protocolo-REST%20API-2B2B2B" alt="REST API" />
  <img src="https://img.shields.io/badge/Wi--Fi-WebServer-00ADEF?logo=wifi&logoColor=white" alt="Wi-Fi" />
  <img src="https://img.shields.io/badge/Display-LCD%201602%20I2C-orange" alt="LCD" />
</p>

---

## 🔗 Links da Entrega

| Recurso | Link |
| --- | --- |
| Repositório GitHub | A preencher |
| Simulação Wokwi | A preencher após criar projeto no Wokwi |
| Vídeo de apresentação (até 3 min) | A preencher |

---

## 👥 Integrantes

| Nome | RM | Turma |
| --- | ---: | --- |
| Enzo Okuizumi | 561432 | 2TDSPG |
| Lucas Barros Gouveia | 566422 | 2TDSPG |
| Milton Marcelino | 564836 | 2TDSPG |
| Luna de Carvalho Guimaraes | 562290 | 2TDSPG |
| Gustavo Okada | 563428 | 2TDSPG |

---

## 🌱 Contexto da Solução — Terra Nova

O **Terra Nova** é um sistema de precisão agrícola que utiliza dados de satélites (NASA POWER, Embrapa SATVeg) para monitorar talhões rurais e emitir alertas de risco climático. Esta entrega de IoT complementa a solução com uma **estação de telemetria de borda (Edge Computing)**, capaz de:

- Ler sensores de campo em tempo real (temperatura, umidade do ar e do solo).
- Exibir dados e alertas em interface local (LCD I2C).
- Acionar atuadores automaticamente com base em limiares configuráveis.
- Disponibilizar os dados via **API REST embarcada** no ESP32, acessível por Wi-Fi.
- Prover um **dashboard web** embutido para visualização e controle remoto.

---

## 🔌 Hardware e Diagrama da Simulação

### Componentes Utilizados

| Componente | Tipo | Função |
| --- | --- | --- |
| ESP32 DevKit-C V4 | Microcontrolador | Processamento central e servidor Wi-Fi |
| DHT22 | **Entrada 1** — Sensor | Temperatura e Umidade do Ar |
| Potenciômetro | **Entrada 2** — Sensor Analógico | Simula Sensor de Umidade do Solo |
| Push Button (verde) | **Entrada 3** — Controle | Alterna páginas do display OLED |
| RGB LED (anodo comum) | **Saída 1** — Atuador | Estado do sistema (Verde/Azul/Vermelho/Amarelo) |
| OLED SSD1306 I2C 128×64 | **Interface Local** | 3 telas alternáveis de telemetria e status |

### Pinagem

| Pino ESP32 | Componente | Descrição |
| --- | --- | --- |
| GPIO 23 | DHT22 (SDA) | Leitura de Temperatura e Umidade |
| GPIO 35 | Potenciômetro (SIG) | Leitura Analógica de Umidade do Solo |
| GPIO 16 | Push Button | Alterna páginas do OLED (INPUT_PULLUP + ISR) |
| GPIO 27 | RGB LED — Red (via resistor 1kΩ) | Canal Vermelho |
| GPIO 26 | RGB LED — Green (via resistor 1kΩ) | Canal Verde |
| GPIO 25 | RGB LED — Blue (via resistor 1kΩ) | Canal Azul |
| GPIO 5 | OLED SDA | I2C Data |
| GPIO 17 | OLED SCL | I2C Clock |

---

## 📡 API REST — Endpoints Documentados

O ESP32 sobe um **WebServer HTTP na porta 80** com os seguintes endpoints:

---

### `GET /`

Serve o **Dashboard Web completo** (HTML/CSS/JS embutido no firmware). Acessível pelo browser na mesma rede Wi-Fi.

**Resposta:** `text/html` — Interface gráfica com Chart.js e controles.

---

### `GET /api/status`

Retorna o estado completo e atualizado do sistema em formato JSON.

**Response Body Example:**

```json
{
  "temperature": 27.3,
  "humidity": 65.0,
  "moisture": 42.8,
  "temp_threshold": 35.0,
  "moisture_threshold": 30.0,
  "irrigation_mode": "AUTO",
  "alert_mode": "AUTO",
  "irrigation_active": false,
  "alert_active": false,
  "alert_message": "Status OK",
  "uptime_seconds": 142,
  "logs": [
    { "timestamp": "[00:02:10]", "text": "Sistema iniciado." },
    { "timestamp": "[00:02:15]", "text": "WiFi Conectado: 192.168.1.50" },
    { "timestamp": "[00:02:20]", "text": "Servidor Web na porta 80 ativo." }
  ]
}
```

| Campo | Tipo | Descrição |
| --- | --- | --- |
| `temperature` | `float` | Temperatura do ar em °C (DHT22) |
| `humidity` | `float` | Umidade relativa do ar em % (DHT22) |
| `moisture` | `float` | Umidade do solo simulada em % (Potenciômetro) |
| `temp_threshold` | `float` | Limiar configurado de temperatura crítica |
| `moisture_threshold` | `float` | Limiar mínimo de umidade do solo para irrigação |
| `irrigation_mode` | `string` | Modo da bomba: `AUTO`, `ON` ou `OFF` |
| `alert_mode` | `string` | Modo do alerta: `AUTO`, `ON` ou `OFF` |
| `irrigation_active` | `bool` | Estado atual da bomba de irrigação |
| `alert_active` | `bool` | Estado atual do LED de alerta |
| `alert_message` | `string` | Mensagem descritiva do alerta ativo |
| `uptime_seconds` | `int` | Tempo de funcionamento em segundos |
| `logs` | `array` | Últimas 10 entradas do log do sistema |

---

### `POST /api/config`

Atualiza os **limiares de controle** e/ou os **modos de operação** dos atuadores. Todos os campos são opcionais; apenas os presentes serão alterados.

**Request Body:**

```json
{
  "temp_threshold": 38.0,
  "moisture_threshold": 25.0,
  "irrigation_mode": "AUTO",
  "alert_mode": "OFF"
}
```

| Campo | Tipo | Valores Aceitos | Descrição |
| --- | --- | --- | --- |
| `temp_threshold` | `float` | Qualquer número | Temperatura máxima antes do alerta |
| `moisture_threshold` | `float` | 0 a 100 | Umidade mínima do solo antes de irrigar |
| `irrigation_mode` | `string` | `"AUTO"`, `"ON"`, `"OFF"` | Controla o modo da bomba |
| `alert_mode` | `string` | `"AUTO"`, `"ON"`, `"OFF"` | Controla o modo do LED de alerta |

**Response Body (200 OK):**

```json
{
  "status": "success",
  "temp_threshold": 38.0,
  "moisture_threshold": 25.0,
  "irrigation_mode": "AUTO",
  "alert_mode": "OFF"
}
```

---

### `POST /api/actuators`

Endpoint alternativo para **controle direto e simplificado** de atuadores por estado nominal (`ON`, `OFF`, `AUTO`).

**Request Body:**

```json
{
  "irrigation": "ON",
  "alert": "OFF"
}
```

**Response Body (200 OK):**

```json
{
  "status": "success",
  "irrigation_active": true,
  "alert_active": false,
  "irrigation_mode": "ON",
  "alert_mode": "OFF"
}
```

---

### Tratamento de Erros

| HTTP Status | Situação | Exemplo Response |
| --- | --- | --- |
| `400` | Body vazio ou JSON inválido | `{"error": "JSON Invalido"}` |
| `404` | Rota não encontrada | `{"error": "Endpoint nao encontrado"}` |

---

## 🧠 Lógica de Controle Edge (IoT-Edge)

O firmware implementa lógica de controle autônomo diretamente no ESP32, sem depender de servidor externo:

### Bomba de Irrigação (`irrigation_mode: AUTO`)

| Condição | Ação |
| --- | --- |
| `moisture < moisture_threshold` | Liga a bomba (LED Azul ON) |
| `moisture >= moisture_threshold` | Desliga a bomba (LED Azul OFF) |

### Alerta de Emergência (`alert_mode: AUTO`)

| Condição | Nível | Mensagem |
| --- | --- | --- |
| `temperature > temp_threshold` (padrão: 35°C) | CRÍTICO | `CRITICO: TEMP ALTA!` |
| `moisture < 15%` | ALTO | `ALERTA: SOLO SECO!` |
| `temperature < 5°C` | ALTO | `ALERTA: RISCO GEADA` |
| Nenhuma das anteriores | OK | `Status OK` |

---

## 📟 Interface Local — Display OLED SSD1306 (3 Páginas)

O botão físico (GPIO 16) ou o endpoint `/api/config` com `{"oled_page": N}` alterna entre as telas:

**Página 1 — Telemetria Climatológica:**
```
== TERRA NOVA IoT ==

27.3C
65%Ar
Solo: 42.8%
```

**Página 2 — Status dos Atuadores:**
```
== ATUADORES ==

Bomba : DESLIG.
Modo  : AUTO

Alerta: OK
Modo  : AUTO
```

**Página 3 — Rede & Alertas:**
```
== REDE & ALERTA ==

192.168.1.50
Port: 80

Status: OK
```

### 🌈 Código de Cores do RGB LED (anodo comum)

| Estado | Cor | R | G | B |
| --- | --- | --- | --- | --- |
| Tudo OK | 🟢 Verde | HIGH | LOW | HIGH |
| Irrigando | 🔵 Azul | HIGH | HIGH | LOW |
| Alerta crítico | 🔴 Vermelho | LOW | HIGH | HIGH |
| Alerta + Irrigando | 🟡 Amarelo | LOW | LOW | HIGH |

---

## 🖥️ Dashboard Web

O dashboard é servido diretamente do ESP32 em `GET /` e também existe como arquivo standalone `dashboard.html` para conexão via IP.

**Funcionalidades:**

| Feature | Descrição |
| --- | --- |
| Cards de telemetria | Exibe Temperatura, Umidade do Ar e Umidade do Solo em tempo real |
| Alerta global de sistema | Banner de emergência exibido quando `alert_active: true` |
| Gráfico em tempo real | Chart.js com histórico de até 10 pontos (Temperatura + Solo) |
| Controle dos atuadores | Botões `AUTO / LIGAR / DESLIGAR` para Bomba e Alerta via `/api/config` |
| Configuração de limiares | Formulário para alterar `temp_threshold` e `moisture_threshold` |
| Console de logs | Últimas 10 entradas do log do sistema ESP32 |

---

## 🚀 Como Executar no Wokwi

### Passo 1 — Criar o Projeto

1. Acesse [wokwi.com](https://wokwi.com) e crie um novo projeto **ESP32**.
2. Substitua o conteúdo do arquivo `sketch.ino` pelo código deste repositório.
3. Substitua o `diagram.json` pelo arquivo deste repositório.
4. Crie o arquivo `libraries.txt` e cole o conteúdo do arquivo deste repositório.

### Passo 2 — Iniciar a Simulação

1. Clique em **Play ▶** no Wokwi.
2. Aguarde o ESP32 se conectar ao `Wokwi-GUEST` (rede Wi-Fi simulada).
3. O **endereço IP** será exibido no Serial Monitor e no LCD.

### Passo 3 — Acessar o Dashboard

1. No Wokwi, clique na aba **"Serial Monitor"** para ver o IP atribuído.
2. O link do dashboard aparecerá na seção **"Network"** do Wokwi (clique em "Open Network Tab").
3. O dashboard abrirá direto no browser com os dados em tempo real.

### Passo 4 — Interagir com o Sistema

- **Potenciômetro**: Gire o knob para simular variação da umidade do solo.
  - Abaixo de 30% → LED Azul (bomba) acende automaticamente.
  - Abaixo de 15% → Alerta Vermelho ativa.
- **DHT22**: Clique no sensor e altere Temperatura/Umidade pelos sliders.
  - Acima de 35°C → Alerta Vermelho ativa.
- **Dashboard**: Use os botões para mudar o modo de controle ou alterar limiares.

---

## 📁 Estrutura do Repositório

```
Disruptive-Architectures-IoT-IOB-IA/
├── sketch.ino       # Firmware principal do ESP32 (WebServer + Sensores + LCD)
├── diagram.json     # Esquemático de hardware para o Wokwi
├── libraries.txt    # Dependências de bibliotecas Arduino para o Wokwi
├── dashboard.html   # Dashboard standalone (abre no browser, conecta ao ESP32)
└── README.md        # Esta documentação
```

---

## 🔧 Bibliotecas Utilizadas

| Biblioteca | Versão | Uso |
| --- | --- | --- |
| `WiFi.h` | Built-in ESP32 | Conexão Wi-Fi |
| `WebServer.h` | Built-in ESP32 | Servidor HTTP na porta 80 |
| `ArduinoJson` | ~6.x | Serialização/Deserialização JSON |
| `DHT sensor library` | ~1.4.x | Leitura do sensor DHT22 |
| `Adafruit Unified Sensor` | ~1.1.x | Dependência do DHT |
| `LiquidCrystal I2C` | ~1.1.x | Controle do Display LCD 1602 I2C |

---

## ✅ Checklist de Requisitos

| Requisito | Status | Implementação |
| --- | :---: | --- |
| Implementação no Wokwi | ✅ | `diagram.json` + `sketch.ino` |
| 2 entradas (sensores) | ✅ | DHT22 (GPIO 23) + Potenciômetro (GPIO 35) |
| 2 saídas (atuadores) | ✅ | RGB LED (GPIOs 25/26/27) — 4 estados de cor |
| 1 interface local (OLED) | ✅ | SSD1306 128×64 I2C (GPIO 5/17) — 3 páginas |
| Botão de controle | ✅ | Push Button GPIO 16 com ISR — alterna páginas OLED |
| Comunicação via Wi-Fi | ✅ | `WiFi.h` conectando ao `Wokwi-GUEST` |
| WebServer / API REST | ✅ | `WebServer.h` na porta 80 |
| Mínimo 3 endpoints JSON | ✅ | `GET /api/status`, `POST /api/config`, `POST /api/actuators` |
| Dashboard de visualização | ✅ | `dashboard.html` standalone com controle de OLED remoto |