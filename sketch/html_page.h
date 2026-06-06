#pragma once

// Dashboard HTML embutido no ESP32 WebServer
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Terra Nova | Dashboard IoT - ESP32</title>
  <script src="https://cdn.tailwindcss.com"></script>
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <link href="https://fonts.googleapis.com/css2?family=Outfit:wght@300;400;500;600;700&display=swap" rel="stylesheet">
  <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
  <style>body { font-family: 'Outfit', sans-serif; }</style>
</head>
<body class="bg-slate-950 text-slate-100 min-h-screen flex flex-col justify-between">
  <header class="border-b border-slate-800 bg-slate-900/60 backdrop-blur-md sticky top-0 z-50">
    <div class="max-w-7xl mx-auto px-4 py-4 flex flex-col sm:flex-row items-center justify-between gap-4">
      <div class="flex items-center space-x-3">
        <div class="bg-emerald-500/10 p-2 rounded-xl border border-emerald-500/20">
          <i class="fa-solid fa-seedling text-emerald-500 text-2xl"></i>
        </div>
        <div>
          <h1 class="text-xl font-bold tracking-tight bg-gradient-to-r from-emerald-400 to-cyan-400 bg-clip-text text-transparent">TERRA NOVA</h1>
          <p class="text-xs text-slate-400 font-medium">Painel IoT do Dispositivo (ESP32 WebServer)</p>
        </div>
      </div>
      <div class="flex items-center flex-wrap gap-3">
        <div class="flex items-center bg-slate-950 border border-slate-800 rounded-xl px-2.5 py-1">
          <label for="esp-ip" class="text-xs text-slate-500 mr-2 font-mono">ESP32 IP:</label>
          <input type="text" id="esp-ip" class="bg-transparent border-none text-xs text-slate-300 font-mono focus:outline-none w-32" placeholder="http://192.168.1.1" value="">
          <button onclick="saveESP32IP()" class="ml-2 px-2 py-0.5 bg-slate-800 hover:bg-slate-700 text-[10px] font-bold rounded transition">Definir</button>
        </div>
        <span id="connection-badge" class="inline-flex items-center px-3 py-1 rounded-full text-xs font-medium bg-red-500/10 text-red-400 border border-red-500/30">
          <span id="connection-dot" class="h-2 w-2 rounded-full bg-red-500 mr-2"></span>
          <span id="connection-text">Desconectado</span>
        </span>
      </div>
    </div>
  </header>

  <main class="max-w-7xl mx-auto px-4 py-8 flex-grow w-full space-y-8">
    <div id="global-alert-box" class="hidden p-4 rounded-xl border flex items-center space-x-3">
      <i class="fa-solid fa-triangle-exclamation text-2xl"></i>
      <div class="flex-grow">
        <h3 class="font-semibold" id="global-alert-title">Alerta</h3>
        <p class="text-sm opacity-90" id="global-alert-desc"></p>
      </div>
    </div>

    <div class="grid grid-cols-1 md:grid-cols-3 gap-6">
      <div class="bg-slate-900/40 border border-slate-800 p-6 rounded-2xl relative overflow-hidden hover:border-slate-700">
        <div class="flex justify-between items-start">
          <div>
            <p class="text-sm font-medium text-slate-400 uppercase tracking-wider">Temperatura do Ar</p>
            <h3 class="text-4xl font-bold mt-2" id="val-temp">--- <span class="text-2xl text-slate-500">C</span></h3>
          </div>
          <div class="p-3 rounded-xl bg-orange-500/10 border border-orange-500/20 text-orange-400">
            <i class="fa-solid fa-temperature-high text-xl"></i>
          </div>
        </div>
        <div class="mt-4 text-xs text-slate-400">Faixa: <span id="txt-limiar-temp" class="text-slate-300 font-semibold">---</span></div>
        <div class="absolute bottom-0 left-0 right-0 h-1 bg-gradient-to-r from-orange-500 to-amber-500"></div>
      </div>
      <div class="bg-slate-900/40 border border-slate-800 p-6 rounded-2xl relative overflow-hidden hover:border-slate-700">
        <div class="flex justify-between items-start">
          <div>
            <p class="text-sm font-medium text-slate-400 uppercase tracking-wider">Umidade do Ar</p>
            <h3 class="text-4xl font-bold mt-2" id="val-humidity">--- <span class="text-2xl text-slate-500">%</span></h3>
          </div>
          <div class="p-3 rounded-xl bg-cyan-500/10 border border-cyan-500/20 text-cyan-400">
            <i class="fa-solid fa-droplet text-xl"></i>
          </div>
        </div>
        <div class="mt-4 text-xs text-slate-400">Sensor: DHT22</div>
        <div class="absolute bottom-0 left-0 right-0 h-1 bg-gradient-to-r from-cyan-500 to-blue-500"></div>
      </div>
      <div class="bg-slate-900/40 border border-slate-800 p-6 rounded-2xl relative overflow-hidden hover:border-slate-700">
        <div class="flex justify-between items-start">
          <div>
            <p class="text-sm font-medium text-slate-400 uppercase tracking-wider">Umidade do Solo</p>
            <h3 class="text-4xl font-bold mt-2" id="val-moisture">--- <span class="text-2xl text-slate-500">%</span></h3>
          </div>
          <div class="p-3 rounded-xl bg-emerald-500/10 border border-emerald-500/20 text-emerald-400">
            <i class="fa-solid fa-water text-xl"></i>
          </div>
        </div>
        <div class="mt-4 text-xs text-slate-400">Solo simulado: <span id="txt-status-hidrico" class="text-slate-400">Lendo...</span></div>
        <div class="absolute bottom-0 left-0 right-0 h-1 bg-gradient-to-r from-emerald-500 to-teal-500"></div>
      </div>
    </div>

    <div class="bg-slate-900/30 border border-slate-800 p-4 rounded-2xl flex flex-col sm:flex-row items-center justify-between gap-4">
      <div class="flex items-center space-x-3">
        <div class="p-2 rounded-xl bg-violet-500/10 border border-violet-500/20 text-violet-400">
          <i class="fa-solid fa-display text-lg"></i>
        </div>
        <div>
          <p class="text-sm font-semibold">Display OLED SSD1306</p>
          <p class="text-xs text-slate-400">Pagina: <span id="txt-oled-page" class="text-violet-400 font-bold">--</span> de 3</p>
        </div>
      </div>
      <div class="flex items-center gap-2">
        <span class="text-xs text-slate-500">Trocar via Wi-Fi:</span>
        <button onclick="setOledPage(0)" id="btn-oled-0" class="px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">Telemetria</button>
        <button onclick="setOledPage(1)" id="btn-oled-1" class="px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">Atuadores</button>
        <button onclick="setOledPage(2)" id="btn-oled-2" class="px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">Rede/Alerta</button>
      </div>
    </div>

    <div class="grid grid-cols-1 lg:grid-cols-3 gap-6">
      <div class="lg:col-span-2 bg-slate-900/20 border border-slate-800 p-6 rounded-2xl flex flex-col space-y-6">
        <h2 class="text-lg font-bold flex items-center space-x-2">
          <i class="fa-solid fa-toggle-on text-emerald-500"></i>
          <span>Controle dos Atuadores</span>
        </h2>
        <div class="grid grid-cols-1 md:grid-cols-2 gap-6">
          <div class="bg-slate-900/50 border border-slate-800 p-5 rounded-xl">
            <div class="flex justify-between items-center">
              <div><h4 class="font-semibold">Bomba (Irrigacao)</h4><p class="text-xs text-slate-400 mt-1">Intensidade manual</p></div>
              <span id="badge-irrigation" class="px-2 py-1 text-xs font-semibold rounded-md bg-slate-800 text-slate-400">--</span>
            </div>
            <div class="mt-4 text-xs text-slate-400">Bomba: <span id="txt-pump-command" class="text-slate-300 font-semibold">--%</span></div>
            <div class="mt-2 text-xs text-slate-500">Ideal: 45% a 55%.</div>
          </div>
          <div class="bg-slate-900/50 border border-slate-800 p-5 rounded-xl">
            <div class="flex justify-between items-center">
              <div><h4 class="font-semibold">LED Temperatura</h4><p class="text-xs text-slate-400 mt-1">RGB Temp</p></div>
              <span id="badge-alert" class="px-2 py-1 text-xs font-semibold rounded-md bg-slate-800 text-slate-400">--</span>
            </div>
            <div class="mt-4 grid grid-cols-3 gap-2">
              <button onclick="setActuatorMode('alert','AUTO')" id="btn-alr-auto" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">AUTO</button>
              <button onclick="setActuatorMode('alert','ON')" id="btn-alr-on" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">LIGAR</button>
              <button onclick="setActuatorMode('alert','OFF')" id="btn-alr-off" class="px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition">DESLIGAR</button>
            </div>
          </div>
        </div>
      </div>
      <div class="bg-slate-900/20 border border-slate-800 p-6 rounded-2xl flex flex-col justify-between">
        <div>
          <h2 class="text-lg font-bold flex items-center space-x-2 mb-4">
            <i class="fa-solid fa-sliders text-emerald-500"></i><span>Limiares</span>
          </h2>
          <div class="space-y-4">
            <div>
              <label class="block text-xs font-semibold text-slate-400 uppercase tracking-wider mb-1">Solo Minimo (%)</label>
              <input type="number" id="input-soil-min-threshold" class="bg-slate-900 border border-slate-800 rounded-xl px-3 py-2 text-sm text-slate-100 focus:outline-none focus:border-emerald-500 w-full" min="0" max="150">
            </div>
            <div>
              <label class="block text-xs font-semibold text-slate-400 uppercase tracking-wider mb-1">Solo Maximo (%)</label>
              <input type="number" id="input-soil-max-threshold" class="bg-slate-900 border border-slate-800 rounded-xl px-3 py-2 text-sm text-slate-100 focus:outline-none focus:border-emerald-500 w-full" min="0" max="150">
            </div>
            <div>
              <label class="block text-xs font-semibold text-slate-400 uppercase tracking-wider mb-1">Temp Minima (C)</label>
              <input type="number" id="input-temp-min-threshold" class="bg-slate-900 border border-slate-800 rounded-xl px-3 py-2 text-sm text-slate-100 focus:outline-none focus:border-emerald-500 w-full" min="-10" max="80">
            </div>
            <div>
              <label class="block text-xs font-semibold text-slate-400 uppercase tracking-wider mb-1">Temp Maxima (C)</label>
              <input type="number" id="input-temp-max-threshold" class="bg-slate-900 border border-slate-800 rounded-xl px-3 py-2 text-sm text-slate-100 focus:outline-none focus:border-emerald-500 w-full" min="-10" max="80">
            </div>
          </div>
        </div>
        <button onclick="saveThresholds()" class="mt-6 w-full py-3 bg-gradient-to-r from-emerald-500 to-cyan-500 hover:from-emerald-400 hover:to-cyan-400 text-slate-950 font-bold rounded-xl shadow-lg transition">Salvar</button>
      </div>
    </div>

    <div class="grid grid-cols-1 lg:grid-cols-3 gap-6">
      <div class="lg:col-span-2 bg-slate-900/20 border border-slate-800 p-6 rounded-2xl">
        <div class="flex flex-col sm:flex-row sm:items-center sm:justify-between gap-2 mb-4">
          <h2 class="text-lg font-bold flex items-center space-x-2">
            <i class="fa-solid fa-chart-line text-emerald-500"></i><span>Grafico em Tempo Real</span>
          </h2>
          <span class="inline-flex items-center px-2.5 py-1 rounded-lg text-xs font-medium bg-slate-950 border border-slate-800 text-slate-400">
            <i class="fa-solid fa-clock-rotate-left mr-2 text-emerald-400"></i>Grafico a cada 10s
          </span>
        </div>
        <div class="h-64 relative w-full"><canvas id="telemetryChart"></canvas></div>
      </div>
      <div class="bg-slate-900/20 border border-slate-800 p-6 rounded-2xl flex flex-col">
        <h2 class="text-lg font-bold flex items-center space-x-2 mb-4">
          <i class="fa-solid fa-terminal text-slate-400"></i><span>Log do ESP32</span>
        </h2>
        <div id="log-console" class="bg-slate-950 border border-slate-900 p-4 rounded-xl text-xs font-mono flex-grow overflow-y-auto space-y-1 text-slate-300" style="max-height:220px">
          <div class="text-slate-500">[Offline] Aguardando...</div>
        </div>
      </div>
    </div>
  </main>

  <footer class="border-t border-slate-800/80 bg-slate-950 py-4 text-center text-xs text-slate-500">
    Global Solution FIAP 2026 - IoT, IoB &amp; Generative IA | Enzo - Lucas - Milton - Luna - Gustavo
  </footer>

  <script>
    const STATUS_INTERVAL_MS = 5000, CHART_INTERVAL_MS = 10000, FETCH_TIMEOUT_MS = 3500, MAX_CHART_POINTS = 20;
    const $ = id => document.getElementById(id);
    const el = {
      ip: $('esp-ip'), connBadge: $('connection-badge'), connDot: $('connection-dot'), connText: $('connection-text'),
      temp: $('val-temp'), humidity: $('val-humidity'), moisture: $('val-moisture'), tempLimit: $('txt-limiar-temp'),
      soilMinThreshold: $('input-soil-min-threshold'), soilMaxThreshold: $('input-soil-max-threshold'),
      tempMinThreshold: $('input-temp-min-threshold'), tempMaxThreshold: $('input-temp-max-threshold'),
      waterStatus: $('txt-status-hidrico'), pumpCommand: $('txt-pump-command'),
      alertBox: $('global-alert-box'), alertTitle: $('global-alert-title'), alertDesc: $('global-alert-desc'),
      oledPage: $('txt-oled-page'), log: $('log-console')
    };
    const baseBtn = 'px-2 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition';
    const activeBtn = 'px-2 py-1.5 text-xs font-bold rounded bg-emerald-500 text-slate-950 transition';
    const activeOledBtn = 'px-3 py-1.5 text-xs font-bold rounded bg-violet-500 text-slate-950 transition';
    const idleOledBtn = 'px-3 py-1.5 text-xs font-medium rounded bg-slate-800 text-slate-300 hover:bg-slate-700 transition';
    let esp32Url = (window.location.protocol === 'file:') ? (localStorage.getItem('esp32_url') || 'http://192.168.1.1') : window.location.origin;
    let offlineCounter = 0, statusBusy = false, statusTimer = null, lastChartAt = 0, lastLogHash = '';
    el.ip.value = esp32Url;

    function normalizeUrl(value) {
      let url = (value || '').trim();
      if (!url) return 'http://192.168.1.1';
      if (!/^https?:\/\//i.test(url)) url = 'http://' + url;
      return url.replace(/\/+$/, '');
    }

    function setConnection(online) {
      el.connBadge.className = online
        ? 'inline-flex items-center px-3 py-1 rounded-full text-xs font-medium bg-emerald-500/10 text-emerald-400 border border-emerald-500/30'
        : 'inline-flex items-center px-3 py-1 rounded-full text-xs font-medium bg-red-500/10 text-red-400 border border-red-500/30';
      el.connDot.className = online ? 'h-2 w-2 rounded-full bg-emerald-500 animate-pulse mr-2' : 'h-2 w-2 rounded-full bg-red-500 mr-2';
      el.connText.textContent = online ? 'Conectado' : 'Desconectado';
    }

    function fmt(value, digits, fallback) {
      const n = Number(value);
      return Number.isFinite(n) ? n.toFixed(digits) : fallback;
    }

    function setMetric(target, value, digits, unit) {
      target.innerHTML = fmt(value, digits, '---') + ' <span class="text-2xl text-slate-500">' + unit + '</span>';
    }

    function timestamp() {
      const n = new Date();
      return String(n.getHours()).padStart(2,'0') + ':' + String(n.getMinutes()).padStart(2,'0') + ':' + String(n.getSeconds()).padStart(2,'0');
    }

    function appendLogLine(container, time, text, cls) {
      const row = document.createElement('div');
      row.className = cls;
      const stamp = document.createElement('span');
      stamp.className = 'text-slate-500';
      stamp.textContent = time + ' ';
      row.appendChild(stamp);
      row.appendChild(document.createTextNode(text || ''));
      container.appendChild(row);
    }

    function addLocalLog(text) {
      appendLogLine(el.log, '[' + timestamp() + ']', text, 'text-cyan-400');
      el.log.scrollTop = el.log.scrollHeight;
    }

    const chartData = {
      labels: [],
      datasets: [
        { label: 'Temperatura (C)', data: [], borderColor: 'rgb(249,115,22)', backgroundColor: 'rgba(249,115,22,0.1)', pointRadius: 2, pointHoverRadius: 4, borderWidth: 2, tension: 0.38, cubicInterpolationMode: 'monotone', yAxisID: 'yTemp' },
        { label: 'Umidade Solo (%)', data: [], borderColor: 'rgb(16,185,129)', backgroundColor: 'rgba(16,185,129,0.1)', pointRadius: 2, pointHoverRadius: 4, borderWidth: 2, tension: 0.38, cubicInterpolationMode: 'monotone', yAxisID: 'yMoisture' }
      ]
    };
    const telemetryChart = new Chart($('telemetryChart').getContext('2d'), {
      type: 'line',
      data: chartData,
      options: {
        responsive: true, maintainAspectRatio: false, animation: { duration: 700, easing: 'easeOutQuart' },
        interaction: { intersect: false, mode: 'index' },
        scales: {
          yTemp: { type: 'linear', position: 'left', ticks: { color: '#94a3b8' }, grid: { color: 'rgba(51,65,85,0.22)' } },
          yMoisture: { type: 'linear', min: 0, max: 150, position: 'right', grid: { drawOnChartArea: false }, ticks: { color: '#94a3b8' } },
          x: { ticks: { color: '#94a3b8', maxRotation: 0 }, grid: { color: 'rgba(51,65,85,0.18)' } }
        },
        plugins: { legend: { labels: { color: '#f1f5f9', usePointStyle: true, pointStyle: 'line' } } }
      }
    });

    function pushChartSample(d, force) {
      const now = Date.now();
      if (!force && now - lastChartAt < CHART_INTERVAL_MS) return;
      lastChartAt = now;
      chartData.labels.push(timestamp());
      chartData.datasets[0].data.push(Number(d.temperature) || 0);
      chartData.datasets[1].data.push(Number(d.moisture) || 0);
      while (chartData.labels.length > MAX_CHART_POINTS) {
        chartData.labels.shift();
        chartData.datasets[0].data.shift();
        chartData.datasets[1].data.shift();
      }
      telemetryChart.update('active');
    }

    function updateWaterStatus(moisture) {
      let text = 'Seco Extremo', cls = 'text-red-500';
      if (moisture > 100) { text = 'Encharcado'; cls = 'text-red-500'; }
      else if (moisture > 70) { text = 'Solo Umido'; cls = 'text-cyan-500'; }
      else if (moisture >= 40) { text = 'Umidade Ideal'; cls = 'text-emerald-500'; }
      else if (moisture >= 20) { text = 'Moderado'; cls = 'text-amber-500'; }
      el.waterStatus.textContent = text;
      el.waterStatus.className = 'font-medium ' + cls;
    }

    function updateAlert(d) {
      if (d.alert_active) {
        el.alertBox.className = 'flex items-center space-x-3 p-4 rounded-xl border border-red-500/30 bg-red-500/10 text-red-400';
        el.alertTitle.textContent = 'Alerta IoT-Edge';
        el.alertDesc.textContent = d.alert_message || 'Alerta ativo.';
      } else {
        el.alertBox.className = 'hidden';
      }
    }

    function updateOled(page) {
      const current = Number.isInteger(Number(page)) ? Number(page) : 0;
      el.oledPage.textContent = current + 1;
      ['btn-oled-0','btn-oled-1','btn-oled-2'].forEach(function(id, i) {
        $(id).className = i === current ? activeOledBtn : idleOledBtn;
      });
    }

    function updateActuatorUI(name, isActive, mode) {
      const badge = $('badge-' + name);
      badge.textContent = isActive ? 'LIGADO' : 'DESLIGADO';
      badge.className = isActive
        ? 'px-2 py-1 text-xs font-bold rounded-md bg-emerald-500/20 text-emerald-400 border border-emerald-500/30'
        : 'px-2 py-1 text-xs font-bold rounded-md bg-slate-800 text-slate-400 border border-slate-700/50';
      ['AUTO','ON','OFF'].forEach(function(m) {
        $('btn-alr-' + m.toLowerCase()).className = m === mode ? activeBtn : baseBtn;
      });
    }

    function updateIrrigationUI(isActive, command) {
      const badge = $('badge-irrigation');
      badge.textContent = isActive ? 'LIGADA' : 'DESLIGADA';
      badge.className = isActive
        ? 'px-2 py-1 text-xs font-bold rounded-md bg-emerald-500/20 text-emerald-400 border border-emerald-500/30'
        : 'px-2 py-1 text-xs font-bold rounded-md bg-slate-800 text-slate-400 border border-slate-700/50';
      el.pumpCommand.textContent = fmt(command, 0, '--') + '%';
    }

    function updateLogs(logs) {
      const list = Array.isArray(logs) ? logs : [];
      const hash = JSON.stringify(list);
      if (hash === lastLogHash) return;
      lastLogHash = hash;
      el.log.innerHTML = '';
      if (!list.length) {
        appendLogLine(el.log, '[Offline]', 'Aguardando...', 'text-slate-500');
        return;
      }
      list.forEach(function(log) {
        const text = String(log.text || '');
        const cls = (text.indexOf('ALERTA') >= 0 || text.indexOf('LIGADA') >= 0) ? 'text-amber-400' : 'text-slate-300';
        appendLogLine(el.log, log.timestamp || '[--:--:--]', text, cls);
      });
      el.log.scrollTop = el.log.scrollHeight;
    }

    function updateStatus(d, forceChart) {
      setConnection(true);
      setMetric(el.temp, d.temperature, 1, 'C');
      setMetric(el.humidity, d.humidity, 0, '%');
      setMetric(el.moisture, d.moisture, 1, '%');
      const tempMin = d.temp_min_threshold ?? 5;
      const tempMax = d.temp_max_threshold ?? d.temp_threshold;
      const soilMin = d.moisture_min_threshold ?? d.moisture_threshold;
      const soilMax = d.moisture_max_threshold ?? 85;
      el.tempLimit.textContent = fmt(tempMin, 1, '---') + ' a ' + fmt(tempMax, 1, '---') + ' C';
      updateOled(d.oled_page);
      if (document.activeElement !== el.soilMinThreshold) el.soilMinThreshold.value = fmt(soilMin, 0, '');
      if (document.activeElement !== el.soilMaxThreshold) el.soilMaxThreshold.value = fmt(soilMax, 0, '');
      if (document.activeElement !== el.tempMinThreshold) el.tempMinThreshold.value = fmt(tempMin, 1, '');
      if (document.activeElement !== el.tempMaxThreshold) el.tempMaxThreshold.value = fmt(tempMax, 1, '');
      updateWaterStatus(Number(d.moisture) || 0);
      updateAlert(d);
      updateIrrigationUI(!!d.irrigation_active, d.pump_command);
      updateActuatorUI('alert', !!d.temp_alert_active, d.alert_mode || 'AUTO');
      pushChartSample(d, forceChart || chartData.labels.length === 0);
      updateLogs(d.logs);
    }

    async function api(path, options) {
      const controller = new AbortController();
      const timeout = setTimeout(function() { controller.abort(); }, FETCH_TIMEOUT_MS);
      try {
        const r = await fetch(esp32Url + path, Object.assign({ cache: 'no-store', signal: controller.signal }, options || {}));
        if (!r.ok) throw new Error('HTTP ' + r.status);
        return await r.json();
      } finally {
        clearTimeout(timeout);
      }
    }

    async function fetchStatus(forceChart) {
      if (statusBusy) return;
      statusBusy = true;
      try {
        const data = await api('/api/status');
        offlineCounter = 0;
        updateStatus(data, !!forceChart);
      } catch(err) {
        offlineCounter++;
        if (offlineCounter > 1) setConnection(false);
      } finally {
        statusBusy = false;
      }
    }

    function restartPolling() {
      if (statusTimer) clearInterval(statusTimer);
      fetchStatus(true);
      statusTimer = setInterval(fetchStatus, STATUS_INTERVAL_MS);
    }

    function saveESP32IP() {
      esp32Url = normalizeUrl(el.ip.value);
      localStorage.setItem('esp32_url', esp32Url);
      el.ip.value = esp32Url;
      offlineCounter = 0;
      addLocalLog('Endpoint atualizado: ' + esp32Url);
      restartPolling();
    }

    async function postConfig(payload, successMessage) {
      try {
        await api('/api/config', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(payload) });
        if (successMessage) addLocalLog(successMessage);
        await fetchStatus(true);
      } catch(e) {
        addLocalLog('Erro de rede ao salvar configuracao.');
      }
    }

    function setActuatorMode(actuator, mode) {
      postConfig({ alert_mode: mode }, 'Modo do LED temp: ' + mode);
    }

    function setOledPage(page) {
      postConfig({ oled_page: page }, 'Tela OLED selecionada: ' + (page + 1));
    }

    function saveThresholds() {
      const soilMin = parseFloat(el.soilMinThreshold.value);
      const soilMax = parseFloat(el.soilMaxThreshold.value);
      const tempMin = parseFloat(el.tempMinThreshold.value);
      const tempMax = parseFloat(el.tempMaxThreshold.value);
      if (![soilMin, soilMax, tempMin, tempMax].every(Number.isFinite)) {
        addLocalLog('Preencha os limiares com numeros validos.');
        return;
      }
      if (soilMin >= soilMax || tempMin >= tempMax) {
        addLocalLog('O valor minimo precisa ser menor que o maximo.');
        return;
      }
      postConfig({
        moisture_min_threshold: soilMin,
        moisture_max_threshold: soilMax,
        temp_min_threshold: tempMin,
        temp_max_threshold: tempMax
      }, 'Configuracoes salvas.');
    }

    restartPolling();
  </script>
</body>
</html>
)rawliteral";
