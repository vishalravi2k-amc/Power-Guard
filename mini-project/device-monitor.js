(() => {
  const $ = (id) => document.getElementById(id);
  const apiInput = $("apiBase");
  const status = $("deviceStatus");
  const chart = $("powerChart");
  let timer = null;
  let history = [];

  const fmt = (value, digits = 2) =>
    Number.isFinite(Number(value)) ? Number(value).toFixed(digits) : "—";

  function renderReading(prefix, load) {
    $(prefix + "v").textContent = fmt(load?.voltage_v) + " V";
    $(prefix + "i").textContent = fmt(load?.current_a, 3) + " A";
    $(prefix + "p").textContent = fmt(load?.power_w) + " W";
  }

  function renderChart(samples) {
    const width = 900, height = 220, pad = 42;
    const values = samples.flatMap(s => [
      Number(s.load1?.power_w), Number(s.load2?.power_w)
    ]).filter(Number.isFinite);
    if (!values.length) {
      chart.innerHTML = '<text x="450" y="110" text-anchor="middle" fill="#66746c">No valid power readings yet</text>';
      return;
    }
    const max = Math.max(1, ...values) * 1.12;
    const x = i => pad + (samples.length < 2 ? 0 : i * (width - 2 * pad) / (samples.length - 1));
    const y = v => height - pad - (v / max) * (height - 2 * pad);
    const pathFor = key => samples.map((s, i) => {
      const value = Number(s[key]?.power_w);
      return Number.isFinite(value) ? (i ? "L" : "M") + x(i) + " " + y(value) : "";
    }).filter(Boolean).join(" ");
    const p1 = pathFor("load1"), p2 = pathFor("load2");
    chart.innerHTML = `
      <line x1="${pad}" y1="${height-pad}" x2="${width-pad}" y2="${height-pad}" stroke="#cbd5cc"/>
      <line x1="${pad}" y1="${pad}" x2="${pad}" y2="${height-pad}" stroke="#cbd5cc"/>
      <text x="8" y="18" fill="#66746c" font-size="12">W</text>
      <text x="${pad}" y="${height-12}" fill="#66746c" font-size="11">Oldest</text>
      <text x="${width-pad}" y="${height-12}" text-anchor="end" fill="#66746c" font-size="11">Latest</text>
      <path d="${p1}" fill="none" stroke="#237a56" stroke-width="3" stroke-linejoin="round"/>
      <path d="${p2}" fill="none" stroke="#4976b8" stroke-width="3" stroke-linejoin="round"/>
      <text x="${width-190}" y="20" fill="#237a56" font-size="13">— Load 1</text>
      <text x="${width-95}" y="20" fill="#4976b8" font-size="13">— Load 2</text>`;
  }

  async function refresh() {
    const base = apiInput.value.trim().replace(/\/+$/, "");
    if (!base) throw new Error("Enter the API base URL.");
    const [latestResponse, historyResponse] = await Promise.all([
      fetch(base + "/api/latest"),
      fetch(base + "/api/history?limit=60")
    ]);
    if (!latestResponse.ok) throw new Error("Latest endpoint returned HTTP " + latestResponse.status);
    if (!historyResponse.ok) throw new Error("History endpoint returned HTTP " + historyResponse.status);
    const latest = await latestResponse.json();
    const historyData = await historyResponse.json();
    renderReading("l1", latest.load1);
    renderReading("l2", latest.load2);
    history = Array.isArray(historyData.samples) ? historyData.samples : [];
    renderChart(history);
    const time = new Date(Number(latest.received_at) * 1000);
    status.textContent = "Connected · " + latest.device_id + " · Last sample " + time.toLocaleTimeString();
  }

  function connect() {
    if (timer) clearInterval(timer);
    status.textContent = "Connecting…";
    refresh().catch(error => { status.textContent = "Connection failed: " + error.message; });
    timer = setInterval(() => {
      refresh().catch(error => { status.textContent = "Waiting for API: " + error.message; });
    }, 2000);
  }

  $("connectBtn").addEventListener("click", connect);
})();
