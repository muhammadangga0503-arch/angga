// ===========================================================================
//  ONE MIX HERITAGE V3 — WebView UI <-> JUCE native bridge
//  Mirrors how ONE_MIX_PRO.exe works: this HTML/JS page is the UI, rendered by
//  WebView2 inside a native JUCE app, and it drives the real ASIO/C++ DSP
//  engine through window.__JUCE__ native functions. C++ pushes meters back via
//  emitEventIfBrowserIsVisible("meters", ...).
// ===========================================================================

// Load JUCE's shipped frontend helper. Copy it to WebUI/juce/index.js before
// building (see prepare-webui.bat / README). We import it dynamically so the
// page still renders if it's missing.
let Juce = null;
try {
  Juce = await import("./juce/index.js");
} catch (e) {
  console.warn("JUCE frontend helper (juce/index.js) not found — running UI-only.");
}

const haveBridge = !!(Juce && window.__JUCE__);

function nativeFn(name) {
  if (haveBridge && typeof Juce.getNativeFunction === "function") {
    try { return Juce.getNativeFunction(name); } catch (e) { /* fall through */ }
  }
  return (...args) => console.log("[no bridge]", name, args);
}

const setMasterFader  = nativeFn("setMasterFader");
const setChannelFader = nativeFn("setChannelFader");
const setChannelMute  = nativeFn("setChannelMute");
const setChannelSolo  = nativeFn("setChannelSolo");
const openAudioSettings = nativeFn("openAudioSettings");

window.OMH = { openAudioSettings: () => openAudioSettings() };

// --- Build the control surface ---------------------------------------------
const NAMES = ["Kick In","Kick Out","Snare","Hi-Hat","Bass","Gtr","Keys","Vox"];
const grid = document.getElementById("grid");

function faderToDb(v){
  if (v <= 0.005) return "-inf";
  const db = v >= 0.76 ? ((v - 0.76) / 0.24) * 10 : 20 * Math.log10(v / 0.76);
  return (db > 0 ? "+" : "") + db.toFixed(1) + " dB";
}

const chMeters = [];

for (let c = 0; c < 8; c++) {
  const strip = document.createElement("div");
  strip.className = "strip";
  strip.innerHTML = `
    <div class="lcd"><div class="ch">CH ${String(c+1).padStart(2,"0")}</div>
      <div class="nm">${NAMES[c]}</div></div>
    <div class="row">
      <button class="sw" data-solo="${c}">SOLO</button>
      <button class="sw" data-mute="${c}">MUTE</button>
    </div>
    <div class="db" id="db-${c}">0.0 dB</div>
    <div class="faderwrap">
      <input type="range" orient="vertical" min="0" max="1" step="0.001" value="0.76" data-fader="${c}">
      <div class="meter"><i id="m-${c}"></i></div>
    </div>`;
  grid.appendChild(strip);
  chMeters.push(document.getElementById(`m-${c}`));
}

// divider + master column
const div = document.createElement("div");
div.className = "divider";
div.textContent = "M1 MAIN PA";
grid.appendChild(div);

const master = document.createElement("div");
master.className = "master";
master.innerHTML = `
  <div class="lcd"><div class="ch">MST 1</div><div class="nm" style="color:#ef4444">MAIN PA</div></div>
  <div class="db" id="db-m">0.0 dB</div>
  <div class="faderwrap">
    <input type="range" orient="vertical" min="0" max="1" step="0.001" value="0.78" id="master-fader">
    <div class="meter"><i id="m-mL"></i></div>
    <div class="meter"><i id="m-mR"></i></div>
  </div>`;
grid.appendChild(master);

// --- Wire events ------------------------------------------------------------
grid.addEventListener("input", (e) => {
  const f = e.target.dataset.fader;
  if (f !== undefined) {
    const v = parseFloat(e.target.value);
    setChannelFader(parseInt(f, 10), v);
    document.getElementById(`db-${f}`).textContent = faderToDb(v);
  }
});

document.getElementById("master-fader").addEventListener("input", (e) => {
  const v = parseFloat(e.target.value);
  setMasterFader(v);
  document.getElementById("db-m").textContent = faderToDb(v);
});

grid.addEventListener("click", (e) => {
  const s = e.target.dataset.solo, m = e.target.dataset.mute;
  if (s !== undefined) {
    const on = e.target.classList.toggle("on-solo");
    setChannelSolo(parseInt(s, 10), on);
  } else if (m !== undefined) {
    const on = e.target.classList.toggle("on-mute");
    setChannelMute(parseInt(m, 10), on);
  }
});

// --- Receive live meters from C++ (emitEventIfBrowserIsVisible) -------------
function onMeters(data) {
  if (!data) return;
  if (Array.isArray(data.channels)) {
    data.channels.forEach((lvl, i) => {
      if (chMeters[i]) chMeters[i].style.height = Math.min(100, lvl * 120) + "%";
    });
  }
  if (Array.isArray(data.masters) && data.masters[0]) {
    const mL = document.getElementById("m-mL");
    const mR = document.getElementById("m-mR");
    if (mL) mL.style.height = Math.min(100, data.masters[0].l * 120) + "%";
    if (mR) mR.style.height = Math.min(100, data.masters[0].r * 120) + "%";
  }
}

if (window.__JUCE__ && window.__JUCE__.backend &&
    typeof window.__JUCE__.backend.addEventListener === "function") {
  window.__JUCE__.backend.addEventListener("meters", onMeters);
} else {
  document.getElementById("warn").textContent =
    "Bridge not active: open this UI inside the native app to drive the ASIO/DSP engine.";
}
