// sparsim-UI: LCD, Tasten, Drehrad, Ventil, Zeit, Log. Protokoll siehe ui/bridge.py.
"use strict";
const $ = (id) => document.getElementById(id);
const NS = "http://www.w3.org/2000/svg";
const SEG_ORDER = "a b c d e f g1 g2 h i j k l m".split(" ");
const FACTORS = ["1", "10", "60", "600", "3600", "max"];
const LOG_MAX = 1000;
const LONG_PRESS = 0.4; // s: kürzer gilt als Klick (press <k> mit sparsim-Default)

let ws, map, valve = { pos_max: 380, pos_contact: 250 }, state = {}, params = {};
let simT = 0, pos = null, motor = "stop", charOf = {};
const logLines = [];

function el(tag, attrs, parent) {
  const e = document.createElementNS(NS, tag);
  for (const [k, v] of Object.entries(attrs || {})) e.setAttribute(k, v);
  if (parent) parent.appendChild(e);
  return e;
}

// ---------- LCD-Geometrie (eigene Zeichnung) ----------
// Segment als gestrecktes Sechseck von p nach q, Dicke w, Lücke gap an beiden Enden
function hexSeg(p, q, w, gap) {
  const dx = q[0] - p[0], dy = q[1] - p[1], len = Math.hypot(dx, dy);
  const ux = dx / len, uy = dy / len, nx = -uy * w / 2, ny = ux * w / 2;
  const a = [p[0] + ux * gap, p[1] + uy * gap], b = [q[0] - ux * gap, q[1] - uy * gap];
  const h = w / 2;
  const pts = [a, [a[0] + ux * h + nx, a[1] + uy * h + ny], [b[0] - ux * h + nx, b[1] - uy * h + ny], b,
               [b[0] - ux * h - nx, b[1] - uy * h - ny], [a[0] + ux * h - nx, a[1] + uy * h - ny]];
  return pts.map((p) => p.map((v) => v.toFixed(1)).join(",")).join(" ");
}

function digit(svg, x, y, segs) {
  const W = 44, H = 80, g = el("g", { transform: `translate(${x},${y}) skewX(-7)` }, svg);
  const P = { TL: [0, 0], TC: [W / 2, 0], TR: [W, 0], ML: [0, H / 2], C: [W / 2, H / 2], MR: [W, H / 2],
              BL: [0, H], BC: [W / 2, H], BR: [W, H] };
  const geo = { a: ["TL", "TR"], b: ["TR", "MR"], c: ["MR", "BR"], d: ["BL", "BR"], e: ["ML", "BL"], f: ["TL", "ML"],
                g1: ["ML", "C"], g2: ["C", "MR"], h: ["TL", "C"], i: ["TC", "C"], j: ["TR", "C"],
                k: ["C", "BR"], l: ["C", "BC"], m: ["C", "BL"] };
  for (const name of SEG_ORDER) {
    const [p, q] = geo[name], diag = "hjkm".includes(name);
    segs.push([segRef(svg, el("polygon", { points: hexSeg(P[p], P[q], diag ? 5 : 6.5, diag ? 6 : 1.5) }, g)), name]);
  }
}

const icons = {
  batt: (g) => { el("rect", { x: 0, y: 3, width: 20, height: 10, rx: 1.5 }, g); el("path", { d: "M20 6v4", "stroke-width": 3 }, g);
                 el("rect", { x: 2.5, y: 5.5, width: 9, height: 5, class: "fill" }, g); },
  radio: (g) => { el("path", { d: "M10 16V6M6 3a6 6 0 0 0 0 8M14 3a6 6 0 0 1 0 8M3 0a10 10 0 0 0 0 14M17 0a10 10 0 0 1 0 14" }, g); },
  inhouse: (g) => { el("path", { d: "M1 9 10 1l9 8M3 7v9h14V7" }, g); el("circle", { cx: 10, cy: 11, r: 2.2, class: "fill" }, g); },
  outhouse: (g) => { el("path", { d: "M1 9 10 1l9 8M3 7v9h8M10 11h11M18 8l3 3-3 3" }, g); },
  moon: (g) => { el("path", { d: "M13 1a8 8 0 1 0 6 12A7 7 0 0 1 13 1z", class: "fill" }, g); },
  snow: (g) => { el("path", { d: "M10 0v18M2 4.5l16 9M2 13.5l16-9" }, g); },
  therm: (g) => { el("path", { d: "M8 12V2a2 2 0 0 1 4 0v10" }, g); el("circle", { cx: 10, cy: 15, r: 3.6, class: "fill" }, g); },
  lock: (g) => { el("path", { d: "M5 8V5a5 5 0 0 1 10 0v3" }, g); el("rect", { x: 2, y: 8, width: 16, height: 10, rx: 1.5, class: "fill" }, g); },
};

const segRefs = []; // [Element, [reg, bit]]
function segRef(svg, e) { e.classList.add("s"); return e; }

function buildLcd() {
  const svg = $("lcd");
  svg.textContent = "";
  segRefs.length = 0;
  const add = (e, rb) => { e.classList.add("s"); segRefs.push([e, rb]); return e; };
  // Wochentage oben
  Object.entries(map.weekdays).forEach(([name, rb], n) => {
    add(el("text", { x: 92 + n * 34, y: 20, "text-anchor": "middle" }, svg), rb).textContent = name;
  });
  // AUTO / MANU links
  add(el("text", { x: 14, y: 52 }, svg), map.symbols.auto).textContent = "AUTO";
  add(el("text", { x: 14, y: 70 }, svg), map.symbols.manu).textContent = "MANU";
  // Ziffern
  const xs = [72, 128, 200, 256];
  map.digits.forEach((dmap, n) => {
    const segs = [];
    digit(svg, xs[n], 34, segs);
    for (const [e, name] of segs) segRefs.push([e, dmap[name]]);
  });
  add(el("circle", { cx: 186, cy: 56, r: 3.5 }, svg), map.colon);
  add(el("circle", { cx: 181, cy: 92, r: 3.5 }, svg), map.colon);
  add(el("circle", { cx: 178, cy: 113, r: 3.5 }, svg), map.point);
  // Symbole rechts und links unten
  const places = { lock: [14, 80], therm: [40, 80], batt: [12, 104], radio: [345, 30], moon: [345, 58],
                   snow: [370, 58], inhouse: [345, 86], outhouse: [370, 86] };
  for (const [name, [x, y]] of Object.entries(places)) {
    const g = add(el("g", { transform: `translate(${x},${y})` }, svg), map.symbols[name]);
    g.classList.add("icon");
    icons[name](g);
  }
  // 25er-Balken mit gedruckter Stunden-Skala
  map.bargraph.forEach((rb, n) => {
    add(el("rect", { x: 34 + n * 13.2, y: 140, width: 10, height: 14, rx: 1 }, svg), rb);
  });
  for (const h of [0, 6, 12, 18, 24])
    el("text", { x: 39 + h * 13.2, y: 170, "text-anchor": "middle", class: "legend" }, svg).textContent = h;
}

function showLcd(hex) {
  const regs = hex.match(/../g).map((b) => parseInt(b, 16));
  const on = (rb) => (regs[rb[0]] >> rb[1]) & 1;
  for (const [e, rb] of segRefs) e.classList.toggle("on", !!on(rb));
  $("lcdtext").textContent = decodeLcd(hex);
}

function decodeLcd(hex) {
  const regs = hex.match(/../g).map((b) => parseInt(b, 16));
  const on = (rb) => (regs[rb[0]] >> rb[1]) & 1;
  let text = "";
  map.digits.forEach((d, n) => {
    const code = SEG_ORDER.reduce((acc, name, i) => acc | (on(d[name]) << i), 0);
    text += charOf[code] ?? "?";
    if (n === 1) text += on(map.colon) ? ":" : on(map.point) ? "." : "";
  });
  const sym = Object.entries(map.symbols).filter(([, rb]) => on(rb)).map(([n]) => n);
  const wd = Object.entries(map.weekdays).filter(([, rb]) => on(rb)).map(([n]) => n);
  return `[${text}] ${sym.concat(wd).join(" ")}`;
}

// ---------- Ventil ----------
function buildValve() {
  const svg = $("valve");
  svg.innerHTML = `
    <rect x="25" y="10" width="70" height="70" rx="8" fill="#ddd" stroke="#888"/>
    <text x="60" y="50" text-anchor="middle" font-size="11" fill="#555">Motor</text>
    <rect id="spindle" x="52" y="80" width="16" height="10" fill="#9aa" stroke="#577"/>
    <line id="contact" x1="20" x2="100" stroke="#c80" stroke-dasharray="4 3"/>
    <rect x="10" y="250" width="100" height="30" fill="#cfd8e3" stroke="#889"/>
    <text x="60" y="270" text-anchor="middle" font-size="10" fill="#557">Ventil</text>
    <text id="dir" x="60" y="140" text-anchor="middle" font-size="26" fill="#2d5d8a"></text>`;
  updateValve();
}

function updateValve() {
  const top = 80, span = 160; // Stößelweg in SVG-Einheiten (pos 0 … pos_max)
  const y = (p) => top + 10 + (p / valve.pos_max) * span;
  $("contact").setAttribute("y1", y(valve.pos_contact));
  $("contact").setAttribute("y2", y(valve.pos_contact));
  const p = pos ?? 0;
  $("spindle").setAttribute("height", y(p) - top);
  const running = motor === "open" || motor === "close";
  $("dir").textContent = motor === "open" ? "▲" : motor === "close" ? "▼" : "";
  let end = "";
  if (pos !== null && pos <= 0) end = "Endlage offen";
  else if (pos !== null && pos >= valve.pos_max) end = "Endlage zu";
  else if (pos !== null && pos >= valve.pos_contact) end = "am Ventil";
  const blocked = running && ((motor === "open" && pos <= 0) || (motor === "close" && pos >= valve.pos_max));
  $("valveinfo").textContent = `pos ${pos ?? "?"} / ${valve.pos_max}\nMotor ${motor}` +
    (end ? `\n${end}` : "") + (blocked ? "\nblockiert" : "");
}

// ---------- Zeit ----------
function showTime() {
  const s = Math.floor(simT), d = Math.floor(s / 86400);
  const hms = [Math.floor(s / 3600) % 24, Math.floor(s / 60) % 60, s % 60].map((v) => String(v).padStart(2, "0")).join(":");
  $("simtime").textContent = `${d ? d + " d " : ""}${hms}` + (simT < 60 ? `.${String(Math.floor((simT % 1) * 1000)).padStart(3, "0")}` : "");
}

function showState() {
  $("pause").textContent = state.paused ? "Weiter" : "Pause";
  $("pause").classList.toggle("active", !!state.paused);
  for (const b of $("factors").children) b.classList.toggle("active", b.dataset.f === state.factor);
}

// ---------- Log ----------
function addLog(line) {
  logLines.push(line);
  if (logLines.length > LOG_MAX) logLines.splice(0, logLines.length - LOG_MAX);
}

let logDirty = false;
function renderLog() {
  if (!logDirty) return;
  logDirty = false;
  let re = null;
  try { re = $("filter").value ? new RegExp($("filter").value, "i") : null; } catch { re = null; }
  const quiet = $("quiet").checked;
  const box = $("log"), atEnd = box.scrollTop + box.clientHeight >= box.scrollHeight - 4;
  const frag = document.createDocumentFragment();
  for (const line of logLines) {
    const kind = line.startsWith("err") ? "err" : line.split(" ")[1];
    if (quiet && (["time", "pos"].includes(kind) || line.startsWith("ok "))) continue;
    const text = kind === "lcd" ? `${line.split(" ")[0]} lcd ${decodeLcd(line.split(" ")[2])}` : line;
    if (re && !re.test(text)) continue;
    const div = document.createElement("div");
    div.className = `k-${kind}`;
    div.textContent = text;
    frag.appendChild(div);
  }
  box.textContent = "";
  box.appendChild(frag);
  if (atEnd) box.scrollTop = box.scrollHeight;
}
setInterval(renderLog, 200);

let knownFaults = [];   // aus data/firmwares.yaml: erwartete Faults dieser Firmware → leise zählen
function showFault(text) {
  const k = knownFaults.find(f => text.includes(f.match));
  if (k) {
    const n = ($("faultknown").dataset.n | 0) + 1;
    $("faultknown").dataset.n = n;
    $("faultknown").textContent = `bekannter Fault (${n}×): ${k.match} — ${k.reason}`;
    $("faultknown").hidden = false;
    return;
  }
  $("fault").hidden = false;
  const n = ($("faulttext").dataset.n | 0) + 1;
  $("faulttext").dataset.n = n;
  $("faulttext").textContent = (n > 1 ? `(${n}) ` : "") + text;
}

// ---------- Ereignisse von sparsim ----------
function onLine(line) {
  addLog(line);
  logDirty = true;
  const p = line.split(" ");
  if (p[0] === "ok") { simT = parseFloat(p[1]); return; }
  if (p[0] === "err" || p[0] === "#") return;
  const t = parseFloat(p[0]);
  if (!isNaN(t) && t > simT) simT = t;
  switch (p[1]) {
    case "lcd": showLcd(p[2]); break;
    case "motor": motor = p[2]; pos = parseInt(p[3].split("=")[1]); updateValve(); break;
    case "pos": pos = parseInt(p[2]); updateValve(); break;
    case "paused": state.paused = true; showState(); break;
    case "fault": showFault(line); break;
    case "cpu": showFault(`CPU ${p[2]} bei t=${p[0]}`); break;
  }
}

function onMessage(m) {
  if (m.type === "hello" || m.type === "start") {
    $("fw").innerHTML = Object.entries(m.fws).map(([n, f]) => `<option value="${n}">${n} (${f / 1e6} MHz)</option>`).join("");
    $("fw").value = m.fw;
    $("fwinfo").textContent = `${m.fw}, f_cpu ${m.f_cpu / 1e6} MHz`;
    valve = m.valve;
    params = m.params;
    knownFaults = m.known_faults || [];
    $("faultknown").hidden = true; $("faultknown").dataset.n = 0;
    for (const inp of document.querySelectorAll("#sliders input")) {
      if (params[inp.dataset.key] !== undefined) inp.value = params[inp.dataset.key];
      inp.nextElementSibling.value = inp.value;
    }
    state = m.state;
    if (m.type === "start") { simT = 0; pos = null; motor = "stop"; addLog(`# Start ${m.fw}`); logDirty = true; }
    showState(); updateValve();
  } else if (m.type === "lines") {
    m.lines.forEach(onLine);
    showTime();
  } else if (m.type === "state") {
    state = m; showState();
  } else if (m.type === "exit") {
    showFault(`sparsim beendet (Code ${m.code})`);
  }
}

function send(line) {
  if (ws && ws.readyState === 1) ws.send(JSON.stringify({ type: "cmd", line }));
}

function connect() {
  ws = new WebSocket(`ws://${location.host}/ws`);
  ws.onopen = () => { $("conn").textContent = "verbunden"; $("conn").className = "good"; };
  ws.onclose = () => { $("conn").textContent = "getrennt"; $("conn").className = "bad"; setTimeout(connect, 1000); };
  ws.onmessage = (e) => onMessage(JSON.parse(e.data));
}

function restart() {
  const p = {};
  for (const inp of document.querySelectorAll("#sliders input")) p[inp.dataset.key] = parseFloat(inp.value);
  $("fault").hidden = true; $("faulttext").dataset.n = 0;
  ws.send(JSON.stringify({ type: "restart", fw: $("fw").value, params: p }));
}

// ---------- Tasten (kurz = Klick, lang = halten; Dauer beim Loslassen) ----------
const held = {};
function keyDown(k) {
  if (held[k]) return;
  const btn = document.querySelector(`.key[data-key="${k}"]`);
  btn.classList.add("down");
  const bar = btn.querySelector(".hold") || btn.appendChild(document.createElement("span"));
  bar.className = "hold";
  const t0 = performance.now();
  held[k] = { t0, timer: setInterval(() => { bar.style.width = `${Math.min(100, (performance.now() - t0) / 50)}%`; }, 50) };
}
function keyUp(k) {
  const h = held[k];
  if (!h) return;
  delete held[k];
  clearInterval(h.timer);
  const btn = document.querySelector(`.key[data-key="${k}"]`);
  btn.classList.remove("down");
  btn.querySelector(".hold").style.width = "0";
  const s = (performance.now() - h.t0) / 1000;
  send(s < LONG_PRESS ? `press ${k}` : `press ${k} ${s.toFixed(2)}`);
}
for (const btn of document.querySelectorAll(".key")) {
  btn.addEventListener("pointerdown", (e) => { btn.setPointerCapture(e.pointerId); keyDown(btn.dataset.key); });
  btn.addEventListener("pointerup", () => keyUp(btn.dataset.key));
  btn.addEventListener("pointercancel", () => keyUp(btn.dataset.key));
}

// ---------- Drehrad ----------
let encPending = 0, encAngle = 0, wheelAcc = 0;
function enc(n) {
  encPending += n;
  encAngle += n * 15;
  $("knob").setAttribute("transform", `rotate(${encAngle})`);
}
setInterval(() => { if (encPending) { send(`enc ${encPending > 0 ? "+" : ""}${encPending}`); encPending = 0; } }, 60);

function buildWheel() {
  const svg = $("wheel");
  el("circle", { r: 56, fill: "#555" }, svg);
  const knob = el("g", { id: "knob" }, svg);
  el("circle", { r: 50, fill: "#777" }, knob);
  for (let a = 0; a < 360; a += 15)
    el("line", { x1: 0, y1: -50, x2: 0, y2: -40, stroke: "#999", "stroke-width": 3, transform: `rotate(${a})` }, knob);
  el("circle", { cx: 0, cy: -30, r: 4, fill: "#ddd" }, knob);
  svg.addEventListener("wheel", (e) => {
    e.preventDefault();
    wheelAcc += e.deltaMode ? e.deltaY * 50 : e.deltaY;
    while (Math.abs(wheelAcc) >= 50) { const d = wheelAcc > 0 ? -1 : 1; enc(d); wheelAcc += d * 50; }
  }, { passive: false });
  let drag = null;
  svg.addEventListener("pointerdown", (e) => { svg.setPointerCapture(e.pointerId); drag = { x: e.clientX, y: e.clientY }; svg.focus(); });
  svg.addEventListener("pointermove", (e) => {
    if (!drag) return;
    const d = (e.clientX - drag.x) - (e.clientY - drag.y); // rechts/hoch = +
    if (Math.abs(d) >= 20) { const n = Math.trunc(d / 20); enc(n); drag = { x: e.clientX, y: e.clientY }; }
  });
  svg.addEventListener("pointerup", () => { drag = null; });
}

// ---------- Tastatur ----------
const KEYMAP = { m: "menu", t: "time", o: "ok", Enter: "ok" };
document.addEventListener("keydown", (e) => {
  if (e.target.tagName === "INPUT" || e.target.tagName === "SELECT") return;
  if (KEYMAP[e.key]) { e.preventDefault(); if (!e.repeat) keyDown(KEYMAP[e.key]); return; }
  const d = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key];
  if (d) { e.preventDefault(); enc(d); return; }
  if (e.key === " ") { e.preventDefault(); togglePause(); }
  else if (e.key >= "1" && e.key <= "6") setFactor(FACTORS[+e.key - 1]);
  else if (e.key === "r" || e.key === "R") restart();
});
document.addEventListener("keyup", (e) => { if (KEYMAP[e.key]) keyUp(KEYMAP[e.key]); });

// ---------- Zeitsteuerung, Regler ----------
function togglePause() { send(state.paused ? "resume" : "pause"); }
function setFactor(f) { send(`realtime ${f}`); }

function buildControls() {
  for (const f of FACTORS) {
    const b = document.createElement("button");
    b.dataset.f = f;
    b.textContent = f === "max" ? "max" : `×${f}`;
    b.title = `Taste ${FACTORS.indexOf(f) + 1}`;
    b.onclick = () => setFactor(f);
    $("factors").appendChild(b);
  }
  $("pause").onclick = togglePause;
  $("restart").onclick = restart;
  $("faultack").onclick = () => { $("fault").hidden = true; $("faulttext").dataset.n = 0; };
  $("filter").oninput = $("quiet").onchange = () => { logDirty = true; };
  for (const inp of document.querySelectorAll("#sliders input")) {
    inp.oninput = () => { inp.nextElementSibling.value = inp.value; send(`set ${inp.dataset.key} ${inp.value}`); };
  }
}

async function main() {
  map = await (await fetch("/lcd-comet.json")).json();
  for (const [ch, code] of Object.entries(map.charset)) if (!(code in charOf)) charOf[code] = ch;
  buildLcd(); buildValve(); buildWheel(); buildControls();
  showLcd("00".repeat(20));
  connect();
}
main();
