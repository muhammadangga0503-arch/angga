# ONE MIX HERITAGE V3 — Native Engine (WebView2 UI + JUCE · ASIO · C++ · DSP)

This is the **same recipe as `ONE_MIX_PRO.exe`**: a native JUCE application whose
UI is an **HTML/CSS/JS page rendered by Microsoft Edge WebView2**, wired to a real
**C++ DSP + ASIO audio engine** through the `window.__JUCE__` bridge.

> Why this architecture? Your web console stays the UI (HTML/JS — easy to design and
> iterate), while audio, ASIO and DSP run in native C++. That is exactly what a
> binary inspection of `ONE_MIX_PRO.exe` shows: JUCE + WebView2 (`ICoreWebView2…`)
> + the `window.__JUCE__` native bridge + an embedded HTML console.

## Two UI modes (pick at build time) — RAM matters on 2 GB laptops

The audio/ASIO/DSP backend (`AudioHost` + `AudioProcessorGraph`) is **identical** in
both modes. Only the UI layer differs, because that is where the RAM goes:

| Mode | CMake | RAM (approx) | Notes |
|------|-------|--------------|-------|
| **native-lite** (default) | `-DOMH_WEBVIEW=OFF` | **~40–80 MB** | UI drawn with plain JUCE widgets. Best for 2 GB RAM. |
| **webview** (like ONE_MIX_PRO) | `-DOMH_WEBVIEW=ON` | ~300–450 MB | HTML UI via WebView2/Chromium. Heavier; tight on 2 GB. |

The build scripts default to **native-lite**. For the WebView build, set
`OMH_WEBVIEW=ON` (see below). The sections on the `window.__JUCE__` bridge below apply
to the **webview** mode; the native UI calls the same `GraphEngine` methods directly.

## How the bridge works (webview mode)

```
 WebUI/index.html + app.js            (the console UI, in WebView2)
        │   JS calls                       ▲  C++ pushes meters
        │   window.__JUCE__ native fns     │  emitEventIfBrowserIsVisible("meters")
        ▼                                  │
 MainComponent (JUCE)  ── withNativeFunction("setChannelFader", …) ──┐
        │                                                            │
        ▼                                                            ▼
 GraphEngine : juce::AudioProcessorGraph of onemix:: AudioProcessor nodes
     HW in ─► EQ ─► Comp ─► Gate ─► Fader/Pan ─► (sum) ─► Master ─► out
        ▲
 AudioProcessorPlayer ──► AudioDeviceManager ──► ASIO / WASAPI / CoreAudio
```

- **JS → C++:** controls call native functions registered in `MainComponent::makeOptions()`
  (`setMasterFader`, `setChannelFader`, `setChannelMute`, `setChannelSolo`, `setChannelEq`,
  `openAudioSettings`).
- **C++ → JS:** a 30 Hz timer sends meter levels with `emitEventIfBrowserIsVisible("meters", …)`,
  received in `app.js` via `window.__JUCE__.backend.addEventListener("meters", …)`.
- **UI assets** under `WebUI/` are embedded as JUCE binary data and served by a
  resource provider (`MainComponent::getResource`).

## What's implemented

| Area | Detail |
|------|--------|
| **UI** | `juce::WebBrowserComponent` with `Backend::webview2`, native integration, resource provider. A compact bridged console (`WebUI/`) drives the engine; drop in your full ONE MIX console HTML the same way. |
| **ASIO / I/O** | `AudioDeviceManager`; the ASIO/device picker opens from the UI (`openAudioSettings` → `AudioDeviceSelectorComponent`). Build with `JUCE_ASIO=1` for ASIO; otherwise WASAPI/CoreAudio/ALSA. |
| **DSP engine** (`GraphEngine`) | A **`juce::AudioProcessorGraph`** — the same model as ONE_MIX_PRO.exe. Each insert is a real `onemix::` `AudioProcessor` node (`EqProcessor`, `CompressorProcessor`, `GateProcessor`, `GainPanProcessor`, `MasterBusProcessor`). Per channel: `HW in → EQ → Comp → Gate → Fader/Pan → (sum) → Master → out`. |
| **Run model** | The graph *is* an `AudioProcessor`, driven by a **`juce::AudioProcessorPlayer`** attached to the `AudioDeviceManager` (ASIO/WASAPI) — again mirroring the .exe (`AudioProcessorPlayer`, `ASIOAudioIODevice`). |
| **Extensible like the .exe** | ONE_MIX_PRO also hosts VST3 (`<PLUGIN format="VST3">`) and aux FX (`<AUX name="Reverb">`). Add those by loading an `AudioPluginInstance` via `AudioPluginFormatManager` and inserting it as a graph node, and by adding aux-send master nodes the same way. |

## Build it (Windows → `.exe`)

Requirements: **Visual Studio 2022** (Desktop C++ workload) and **CMake ≥ 3.22**.

**Easiest — one click (native-lite, for 2 GB RAM):**
1. Double-click **`build-windows.bat`**. It configures (downloads JUCE) and builds.
2. Your binary: `build\OneMixHeritageEngine_artefacts\Release\ONE MIX HERITAGE V3 Engine.exe`.

**WebView2 UI instead (like ONE_MIX_PRO):** open a terminal in this folder and run
`set OMH_WEBVIEW=ON` then `build-windows.bat` (the script then also installs the
`window.__JUCE__` helper automatically). Or with CMake directly:
`cmake -B build -DOMH_WEBVIEW=ON` → `cmake --build build --config Release`.

**Open in Visual Studio (MSVC):** double-click **`generate-msvc.bat`** → creates and
opens `build\OneMixHeritageEngine.sln`. Set config **Release**, Startup Project
`OneMixHeritageEngine`, Build. (Set `OMH_WEBVIEW=ON` first for the WebView build.)

**No compiler? Use CI:** push to GitHub; `.github/workflows/build-windows.yml` builds the
`.exe` on a Windows runner and uploads it as the artifact *OneMixHeritageEngine-windows-x64*.

> The WebView UI needs JUCE's shipped frontend helper. The build scripts copy it
> automatically after the first configure (from
> `build/_deps/juce-src/modules/juce_gui_extra/native/javascript/index.js`). To do it
> manually, run **`prepare-webui.bat`**.

### Enabling ASIO
Set `ASIO_SDK_DIR` before running the build scripts (download the SDK from
<https://www.steinberg.net/developers/>). No hardware ASIO device? Install
**ASIO4ALL** (<https://asio4all.org/>). WebView2 runtime ships with Windows 10/11;
on older systems install the Evergreen WebView2 runtime.

## Project layout

```
CMakeLists.txt            # JUCE app, NEEDS_WEB_BROWSER + NEEDS_WEBVIEW2, embeds WebUI/
build-windows.bat         # one-click build -> .exe
generate-msvc.bat         # generate + open Visual Studio solution
prepare-webui.bat         # copy JUCE's window.__JUCE__ helper into WebUI/juce/
OneMixHeritageEngine.jucer # optional Projucer project
.github/workflows/        # CI that outputs a downloadable .exe
WebUI/
  index.html, app.js      # the WebView UI (your console goes here)
  juce/                   # JUCE frontend helper (copied in at build time)
Source/
  Main.cpp                # app entry; picks UI at build time (OMH_WEBVIEW)
  AudioHost.(h|cpp)       # shared backend: device + AudioProcessorPlayer + engine
  plugins/OneMixPlugins.h # onemix:: AudioProcessor DSP nodes (EQ/Comp/Gate/Fader/Master)
  engine/GraphEngine.*    # builds & wires the juce::AudioProcessorGraph
  ui/NativeComponent.*    # lightweight JUCE UI  (default, ~40–80 MB)
  ui/WebViewComponent.*   # WebView2 HTML UI      (OMH_WEBVIEW=ON)
```

## Swapping in your full console UI
Replace `WebUI/index.html` (and assets) with your ONE MIX HERITAGE console, then in
its JavaScript call the same native functions where the controls change, e.g.:

```js
import * as Juce from "./juce/index.js";
const setChannelFader = Juce.getNativeFunction("setChannelFader");
// when a fader moves:
setChannelFader(channelIndex, value0to1);
```

Add more `withNativeFunction(...)` handlers in `MainComponent::makeOptions()` for every
extra control (sends, inserts, DSP rack, recorder), and push whatever live data you
need back with `emitEventIfBrowserIsVisible(...)`.

## Notes
- Real-time parameters are `std::atomic`, so the UI thread and audio thread never block.
- This project has not been compiled in the environment it was authored in; if the
  Windows build reports a compiler error, send the message and it can be fixed.
