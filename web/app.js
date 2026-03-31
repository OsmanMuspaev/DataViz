const pollStatus = document.querySelector('#poll-status');
const updatedEl = document.querySelector('#chart-updated');
const refreshBtn = document.querySelector('#refresh');
const channelInput = document.querySelector('#channel');
const intervalInput = document.querySelector('#interval');
const togglePollBtn = document.querySelector('#toggle-poll');
const panelToggleBtn = document.querySelector('#panel-toggle');
const panelOverlay = document.querySelector('#panel-overlay');
const panel = document.querySelector('#panel');

// init channel from URL ?channel=
const params = new URLSearchParams(location.search);
const chParam = params.get('channel');
if (chParam) channelInput.value = chParam;

const getChannel = () => (channelInput.value.trim() || 'main');

let lastHash = null;

async function fetchChart() {
  pollStatus.textContent = 'Запрос...';
  try {
    const res = await fetch(`/api/chart?channel=${encodeURIComponent(getChannel())}`);
    if (res.status === 204) {
      pollStatus.textContent = 'Нет данных';
      return;
    }
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const data = await res.json();
    renderChart(data);
    pollStatus.textContent = 'Готово';
  } catch (err) {
    pollStatus.textContent = 'Ошибка: ' + err.message;
  }
}

function renderChart(data) {
  // avoid needless rerender to сохранять zoom
  const hash = JSON.stringify(data);
  if (hash === lastHash) return;
  lastHash = hash;

  if (!data || !data.traces) {
    updatedEl.textContent = 'нет данных';
    Plotly.purge('chart');
    return;
  }
  const layout = data.layout || {};
  // uirevision сохраняет зум/панорамирование при обновлении данных
  layout.uirevision = (data.meta && data.meta.uirevision) || `chan-${getChannel()}`;
  Plotly.react('chart', data.traces, layout);
  const timestamp = data.meta && data.meta.updated_at;
  if (timestamp) {
    const dt = new Date(timestamp * 1000);
    updatedEl.textContent = 'обновлено ' + dt.toLocaleTimeString();
  } else {
    updatedEl.textContent = 'обновлено';
  }

  if (data.meta && data.meta.poll_ms) {
    const ms = Number(data.meta.poll_ms);
    if (Number.isFinite(ms) && ms > 0) {
      intervalInput.value = ms;
      restartPolling(ms);
    }
  }
}

let pollTimer = null;
let pollMs = 2000;

function restartPolling(ms) {
  pollMs = ms || (parseInt(intervalInput.value, 10) || 2000);
  if (pollTimer) clearInterval(pollTimer);
  pollTimer = setInterval(fetchChart, pollMs);
  pollStatus.textContent = `Пуллинг каждые ${pollMs} мс`;
}

togglePollBtn.addEventListener('click', () => {
  if (pollTimer) {
    clearInterval(pollTimer);
    pollTimer = null;
    pollStatus.textContent = 'Пауза';
  } else {
    restartPolling();
  }
});

refreshBtn.addEventListener('click', fetchChart);
intervalInput.addEventListener('change', () => restartPolling());
channelInput.addEventListener('change', () => { lastHash = null; fetchChart(); });

restartPolling();
fetchChart();

// panel toggle logic
function closePanel() {
  panelOverlay.classList.remove('open');
}
function openPanel() {
  panelOverlay.classList.add('open');
}

panelToggleBtn.addEventListener('click', (e) => {
  e.stopPropagation();
  if (panelOverlay.classList.contains('open')) closePanel();
  else openPanel();
});

panelOverlay.addEventListener('click', closePanel);
panel.addEventListener('click', (e) => e.stopPropagation());
