<p align="center">
  <img src="docs/assets/img/quadra_icon.png" alt="Quadraq logo" width="96">
</p>

<h1 align="center">Quadraq (by Fanfare)</h1>

<p align="center">
  <strong>Five classic instruments in one free, zero-DRM, 4-slot workstation plugin.</strong><br>
  VST3 · CLAP · AU (macOS Universal) · Windows / macOS / Linux Standalone · GPL v3 · 24 Languages
</p>

<p align="center">
  <a href="https://openrig-host.github.io/Quadraq/">Website</a> ·
  <a href="https://openrig-host.github.io/Quadraq/manual.html">Manual (24 Languages)</a> ·
  <a href="https://github.com/openrig-host/Quadraq/releases">Downloads</a> ·
  <a href="https://openrig-host.github.io/fanfare/">Fanfare Live Host</a>
</p>

---

**Quadraq** brings all five boutique [Fanfare](https://openrig-host.github.io/fanfare/) instruments together into a single DAW-ready and standalone multi-instrument workstation. Open it up, browse over **700 ready-to-play sounds**, and stack up to **four instruments at once** for splits, layers, and live or studio sessions — with no accounts, no dongles, and no tracking.

## Five Instruments, One Shared Home

| Instrument | What It Does |
|---|---|
| **Tapedeck** | 4-part SF2 / SFZ player with per-deck envelopes, filters, tuning, shared FX, drag-and-drop loading, and the free ~2 GB commercial-safe Sound Library (starts ready with *Fanfare Grand / Chateau Piano*). |
| **Doo-B Organ** | 91-tonewheel drawbar organ with key click, harmonic percussion, scanner vibrato/chorus, four vintage tube overdrive circuits (*122 Tube*, *147 Grind*, *Lord Stack*, *Warm Iron*), Leslie 122/147/760 cabinets (Open/Closed), animated half-moon switch, and a 49-key waterfall manual. |
| **Electric Piano** | Physically modeled *Room 73* Rhodes tines and *Room 200A* Wurlitzer reeds with bark, bell, stereo tremolo, phaser, chorus, Leslie, tape delay, and vintage amp drive — zero sample download required. |
| **Poloshirt FM** | 6-operator FM synth with 32 algorithms, five vintage hardware topologies, 558 categorized factory presets, live algorithm diagram, and `.syx` DX7 cartridge import. |
| **Hairspray VA** | Dual-oscillator virtual analog polysynth with ladder/SVF filtering, chorus, delay, reverb, and 100+ studio patches. |

## 4-Slot MULTI Workstation

Quadraq opens straight into the **MULTI** workspace so you can build splits and layers in seconds:

- **SOUNDS:** Unified cross-engine browser indexing 700+ Multis, Tapedeck patches, B3 registrations, E-Piano models, FM banks, and VA patches with instant search, engine/category filters, and studio artwork previews.
- **MIXER:** 4-slot console strips with Omni or per-channel MIDI routing, **Out A–D** multi-out buses, Mute/Solo, calibrated stereo dB meters, pan, and **Aux 1–3** sends.
- **FX:** Three modular 4-slot Aux FX racks (3-Band EQ, Juno Chorus, Ping-Pong Delay with tempo sync, Lush Reverb, Bus Compressor, Tube Drive) plus a **10-band draggable Master Graphic EQ** with live post-EQ RTA spectrum analyzer and output limiter.
- **STACK:** Visual keyboard split editor with drag handles, Learn Low / Learn High, per-slot transpose, and per-slot **Sustain / Mod Wheel / CC** MIDI filters (assigned B3 drawbar CCs automatically pierce the CC filter).

## Shared Sound Library & 24 Languages

- **Never download twice:** Quadraq shares its Sound Library (`%APPDATA%\Fanfare\sound_library` on Windows, `~/Library/Application Support/Fanfare/sound_library` on macOS) and settings with [Fanfare Live](https://openrig-host.github.io/fanfare/). If Fanfare already downloaded the ~2 GB starter packs, Quadraq detects them automatically on first launch.
- **24 interface languages:** Full live language switching across 24 locales via the footer bar, with gzip-compressed bundled catalogs extracted once on first run.

## Deliverables

Pre-built releases are published on the [Releases](https://github.com/openrig-host/Quadraq/releases) page:

- **Windows x64:** Guided installer (`Quadraq-*-Windows-x64-Setup.exe` — installs `Quadraq.vst3`, `Quadraq.clap`, and `Quadraq.exe` to standard system plugin folders) plus a portable `.zip`
- **macOS Universal (Apple Silicon + Intel):** Universal `.pkg` installer (`Quadraq-*-macOS-Universal.pkg` — installs `Quadraq.component` AU, `Quadraq.vst3`, `Quadraq.clap`, and `Quadraq.app` to standard system folders) plus a signed, notarized `.zip`
- **Linux (x86_64):** `Quadraq-*-Linux-x86_64.tar.gz` containing `Quadraq.vst3`, `Quadraq.clap`, `Quadraq` Standalone (ALSA/JACK), and an `install-linux.sh` script (`~/.vst3`, `~/.clap`, `~/.local/bin`)

## Building from Source

Quadraq compiles the five instrument engines and shared UI libraries directly from a sibling checkout of [openrig-host/fanfare](https://github.com/openrig-host/fanfare) (`-DFANFARE_SOURCE_DIR=<path>/Source`, default `../fanfare/Source`).

### Windows (Visual Studio 2022 / 2026 + JUCE 8)

```bat
cmake -S . -B build -A x64 -DJUCE_ROOT=C:/JUCE -DFANFARE_SOURCE_DIR=../fanfare/Source
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Outputs land in `build/FanfareQuadra_artefacts/Release/`:
- `VST3/Quadraq.vst3`
- `CLAP/Quadraq.clap`
- `Standalone/Quadraq.exe`

### macOS (Xcode / Ninja + JUCE 8)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_ROOT=$HOME/JUCE -DFANFARE_SOURCE_DIR=../fanfare/Source
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Outputs land in `build/FanfareQuadra_artefacts/Release/`:
- `AU/Quadraq.component`
- `VST3/Quadraq.vst3`
- `CLAP/Quadraq.clap`
- `Standalone/Quadraq.app`

## Tests

- `Quadra_render_test` — Headless audio render (48 kHz, oversized block chunking, 0 NaN/Inf), APVTS parameter bridge, tempo sync, 10-band Master EQ persistence, unified SOUNDS catalog/loading, v1/v2 state round-trip, and live multi-language editor paint tests.
- `Quadra_vst3_load_test` — Hosts the built `Quadraq.vst3` through JUCE's `VST3PluginFormat`, verifies parameter exposure, MIDI rendering, editor lifecycle, and state recall.

## License

Licensed under **GNU General Public License v3.0 (GPL v3)** — free, open-source, and zero-DRM forever.
