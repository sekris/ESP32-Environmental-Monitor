#ifndef DASHBOARD_H

#define DASHBOARD_H

const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">

<title>ESP32 Environmental Monitor</title>

<script src="https://cdn.jsdelivr.net/npm/chart.js"></script>

<style>
* {
  box-sizing: border-box;
}

body {
  background: #101827;
  color: #f1f5f9;
  font-family: Arial, sans-serif;
  margin: 0;
  padding: 25px;
}

h1 {
  text-align: center;
}

.status {
  text-align: center;
  color: #22c55e;
  margin-bottom: 30px;
}

.dashboard {
  max-width: 1100px;
  margin: auto;
}

.cards {
  display: grid;
  grid-template-columns: repeat(
    auto-fit, minmax(200px, 1fr)
  );
  gap: 18px;
}

.card, .chart-card {
  background: #1e293b;
  padding: 22px;
  border-radius: 12px;
}

.label {
  color: #94a3b8;
}

.value {
  font-size: 34px;
  font-weight: bold;
  margin-top: 15px;
}

.charts {
  display: grid;
  grid-template-columns: repeat(
    auto-fit, minmax(300px, 1fr)
  );
  gap: 18px;
  margin-top: 25px;
}

.chart-container {
  position: relative;
  height: 260px;
}

.chart-card h3 {
  margin-top: 0;
}

.footer {
  text-align: center;
  color: #94a3b8;
  margin-top: 25px;
}

button {
  background: #2563eb;
  color: white;
  border: none;
  padding: 10px 18px;
  border-radius: 7px;
  cursor: pointer;
  margin-top: 15px;
}

button:hover {
  background: #1d4ed8;
}

@media (max-width: 600px) {
  body {
    padding: 12px;
  }

  .charts {
    grid-template-columns: 1fr;
  }
}
</style>
</head>

<body>

<div class="dashboard">

<h1>Environmental Monitor</h1>

<div class="status" id="connectionStatus">
Connecting...
</div>

<div class="cards">

  <div class="card">
    <div class="label">Temperature</div>
    <div class="value">
      <span id="temperature">--</span> °C
    </div>
  </div>

  <div class="card">
    <div class="label">Humidity</div>
    <div class="value">
      <span id="humidity">--</span> %
    </div>
  </div>

  <div class="card">
    <div class="label">Pressure</div>
    <div class="value">
      <span id="pressure">--</span> hPa
    </div>
  </div>

</div>

<div class="charts">

  <div class="chart-card">
    <h3>Temperature (°C)</h3>
    <div class="chart-container">
      <canvas id="temperatureChart"></canvas>
    </div>
  </div>

  <div class="chart-card">
    <h3>Humidity (%)</h3>
    <div class="chart-container">
      <canvas id="humidityChart"></canvas>
    </div>
  </div>

  <div class="chart-card">
    <h3>Pressure (hPa)</h3>
    <div class="chart-container">
      <canvas id="pressureChart"></canvas>
    </div>
  </div>

</div>

<button onclick="loadHistory()">Reload history</button>

<div class="footer">
  Last update: <span id="lastUpdate">--</span>
  <br>
  Raw records / 30-second averages: <span id="recordCount">0 / 0</span>
</div>

</div>

<script>

// Chart configuration

function createChart(canvasId, label, color, unit) {

  return new Chart(
    document.getElementById(canvasId),
    {
      type: 'line',

      data: {
        labels: [],
        datasets: [{
          label: label,
          data: [],
          borderColor: color,
          backgroundColor: color + '22',
          borderWidth: 2,
          fill: true,
          tension: 0.3,
          pointRadius: 0
        }]
      },

      options: {
        responsive: true,
        maintainAspectRatio: false,

        interaction: {
          intersect: false,
          mode: 'index'
        },

        scales: {
          x: {
            ticks: {
              color: '#94a3b8',
              maxTicksLimit: 7
            },
            grid: {
              color: '#334155'
            }
          },

          y: {
            ticks: {
              color: '#94a3b8',
              callback: function(value) {
                return value + ' ' + unit;
              }
            },
            grid: {
              color: '#334155'
            }
          }
        },

        plugins: {
          legend: {
            display: false
          }
        }
      }
    }
  );
}

// Create three charts

const temperatureChart = createChart(
  'temperatureChart',
  'Temperature',
  '#f59e0b',
  '°C'
);

const humidityChart = createChart(
  'humidityChart',
  'Humidity',
  '#38bdf8',
  '%'
);

const pressureChart = createChart(
  'pressureChart',
  'Pressure',
  '#34d399',
  'hPa'
);

// Load live sensor data

async function updateData() {

  try {

    const response = await fetch('/data');

    if (!response.ok) {
      throw new Error('HTTP error');
    }

    const data = await response.json();

    document.getElementById('temperature').textContent =
      Number(data.temperature).toFixed(2);

    document.getElementById('humidity').textContent =
      Number(data.humidity).toFixed(2);

    document.getElementById('pressure').textContent =
      Number(data.pressure).toFixed(2);

    document.getElementById('connectionStatus').textContent =
      'Connected';

    document.getElementById('lastUpdate').textContent =
      new Date().toLocaleTimeString();

  } catch(error) {

    document.getElementById('connectionStatus').textContent =
      'Connection lost';

  }
}

// Load historical CSV data and plot 30-second averages

const AVERAGING_INTERVAL_MS = 30000;

function calculateAverages(records) {

  if (records.length === 0) {
    return [];
  }

  // Anchor the first averaging window to the first recorded sample.
  // This avoids depending on the ESP32's millis() value being aligned
  // to an exact 30-second boundary.
  const firstTimestamp = records[0].timestamp;
  const buckets = new Map();

  records.forEach(record => {

    const bucketIndex = Math.floor(
      (record.timestamp - firstTimestamp) / AVERAGING_INTERVAL_MS
    );

    if (!buckets.has(bucketIndex)) {
      buckets.set(bucketIndex, {
        timestamp: firstTimestamp + bucketIndex * AVERAGING_INTERVAL_MS,
        temperatureSum: 0,
        humiditySum: 0,
        pressureSum: 0,
        count: 0
      });
    }

    const bucket = buckets.get(bucketIndex);

    bucket.temperatureSum += record.temperature;
    bucket.humiditySum += record.humidity;
    bucket.pressureSum += record.pressure;
    bucket.count++;
  });

  return Array.from(buckets.values())
    .sort((a, b) => a.timestamp - b.timestamp)
    .map(bucket => ({
      timestamp: bucket.timestamp,
      temperature: bucket.temperatureSum / bucket.count,
      humidity: bucket.humiditySum / bucket.count,
      pressure: bucket.pressureSum / bucket.count,
      samples: bucket.count
    }));
}

function formatElapsedTime(milliseconds) {

  const totalSeconds = Math.floor(milliseconds / 1000);
  const minutes = Math.floor(totalSeconds / 60);
  const seconds = totalSeconds % 60;

  return minutes + ':' + String(seconds).padStart(2, '0');
}

async function loadHistory() {

  try {

    const response = await fetch('/history');

    if (!response.ok) {
      throw new Error('Cannot load history');
    }

    const csv = await response.text();
    const lines = csv.trim().split(/\r?\n/);

    if (lines.length < 2) {
      temperatureChart.data.labels = [];
      humidityChart.data.labels = [];
      pressureChart.data.labels = [];

      temperatureChart.data.datasets[0].data = [];
      humidityChart.data.datasets[0].data = [];
      pressureChart.data.datasets[0].data = [];

      temperatureChart.update();
      humidityChart.update();
      pressureChart.update();

      document.getElementById('recordCount').textContent = '0 / 0';
      return;
    }

    const records = [];

    for (let i = 1; i < lines.length; i++) {

      const columns = lines[i].split(',');

      if (columns.length !== 4) continue;

      const timestamp = Number(columns[0]);
      const temperature = Number(columns[1]);
      const humidity = Number(columns[2]);
      const pressure = Number(columns[3]);

      if (![timestamp, temperature, humidity, pressure]
          .every(Number.isFinite)) {
        continue;
      }

      records.push({
        timestamp,
        temperature,
        humidity,
        pressure
      });
    }

    // Sort raw records chronologically before averaging.
    records.sort((a, b) => a.timestamp - b.timestamp);

    const averages = calculateAverages(records);

    // Display elapsed time from the first recorded sample.
    const firstTimestamp = records.length > 0
      ? records[0].timestamp
      : 0;

    const labels = averages.map(record =>
      formatElapsedTime(record.timestamp - firstTimestamp)
    );

    temperatureChart.data.labels = labels;
    humidityChart.data.labels = labels;
    pressureChart.data.labels = labels;

    temperatureChart.data.datasets[0].data =
      averages.map(record => record.temperature);

    humidityChart.data.datasets[0].data =
      averages.map(record => record.humidity);

    pressureChart.data.datasets[0].data =
      averages.map(record => record.pressure);

    temperatureChart.update();
    humidityChart.update();
    pressureChart.update();

    // Show raw CSV records and plotted 30-second averages.
    document.getElementById('recordCount').textContent =
      records.length + ' raw / ' + averages.length + ' averages';

  } catch(error) {

    console.error('History error:', error);

  }
}

// Initial loading

updateData();
loadHistory();

// Automatic updates

setInterval(updateData, 2000);
setInterval(loadHistory, 30000);

</script>

</body>
</html>
)HTML";

#endif

