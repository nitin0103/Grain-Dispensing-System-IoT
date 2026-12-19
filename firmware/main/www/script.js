const $ = (id) => document.getElementById(id);
let lastTarget = 0;

async function refresh() {
  try {
    const response = await fetch('/api/status', {cache: 'no-store'});
    if (!response.ok) throw new Error(`Status HTTP ${response.status}`);
    const data = await response.json();
    $('weight').textContent = Number(data.weight_g).toFixed(1);
    $('target').textContent = data.target_g > 0 ? `${Number(data.target_g).toFixed(1)} g` : '— g';
    $('sensor').textContent = data.sensor_ok ? 'Ready' : 'Not available';
    $('state').textContent = data.dispensing ? 'Dispensing' : (data.sensor_ok ? 'Ready' : 'Sensor error');
    $('bar').style.width = data.target_g > 0
      ? `${Math.min(100, Math.max(0, data.weight_g / data.target_g * 100))}%` : '0%';
    lastTarget = Number(data.target_g) || lastTarget;
    $('message').textContent = data.dispensing ? 'Dispensing in progress.' :
      (data.sensor_ok ? 'System connected.' : 'Check the HX711 wiring and sensor.');
  } catch (error) {
    $('state').textContent = 'Offline';
    $('message').textContent = `Cannot reach ESP32: ${error.message}`;
    $('message').classList.add('error');
  }
}

async function postJson(path, body) {
  const response = await fetch(path, {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify(body || {})
  });
  if (!response.ok) {
    const message = await response.text();
    throw new Error(message || `Request failed (${response.status})`);
  }
  return response.json();
}

$('start').addEventListener('click', async () => {
  const target = Number($('targetInput').value);
  if (!Number.isFinite(target) || target <= 0 || target > 50000) {
    $('message').textContent = 'Enter a target between 1 and 50000 grams.';
    $('message').classList.add('error');
    return;
  }
  try {
    await postJson('/api/dispense', {target_g: target});
    $('message').classList.remove('error');
    $('message').textContent = 'Dispensing request accepted.';
    refresh();
  } catch (error) {
    $('message').textContent = error.message;
    $('message').classList.add('error');
  }
});

$('stop').addEventListener('click', async () => {
  try {
    await postJson('/api/stop');
    $('message').classList.remove('error');
    $('message').textContent = 'Stop command sent.';
    refresh();
  } catch (error) {
    $('message').textContent = error.message;
    $('message').classList.add('error');
  }
});

refresh();
setInterval(refresh, 1000);
