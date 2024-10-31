<p align="center">
  <img src="assets/malemu_logo.png" alt="MalEmu logo" width="160">
</p>

<h1 align="center">MalEmu</h1>

[![Build status](https://github.com/0xMohammedHassan/MalEmu/actions/workflows/build.yml/badge.svg)](https://github.com/0xMohammedHassan/MalEmu/actions/workflows/build.yml)
[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows-lightgrey.svg)]()
[![Status](https://img.shields.io/badge/status-alpha-orange.svg)]()

> A Windows-first malware analysis toolkit: static PE inspection plus a Unicorn-powered dynamic emulator with 90+ Win32 API hooks and runtime IOC extraction.

MalEmu lets you point a single GUI at a suspicious `.exe`, see what the headers and sections look like, then watch the binary execute inside an emulated Windows environment without ever running on the host. As the code runs, hooks decode every API call, scrape strings out of memory, and surface URLs / IPs / mutexes / file paths so you can hand a triage report to the next analyst.

<p align="center">
  <img src="assets/screenshot_gui_main.png" alt="MalEmu GUI mid-emulation: ATT&amp;CK, capa, and YARA panels firing live alongside the disassembly, hex output, memory dump, emulation log, anti-anti-emulation toggles, and detected strings panes." width="100%">
  <br>
  <sub><i>MalEmu GUI mid-emulation on a synthetic sample -- ATT&amp;CK techniques (T1071.001, T1071.004, T1124, T1497.001, T1622), capa capabilities (delay-execution), and YARA matches all firing live in the side panels while the emulation log streams the decoded API trace.</i></sub>
</p>

This repository is a fork-and-rename of the original PolyTest project, restructured for portable builds, CI, and an open roadmap. It is **alpha software** -- expect rough edges.

---

## Designed for

MalEmu is purpose-built for a specific slice of the malware-analysis workflow. Knowing what it's for (and what it isn't) up front saves time:

**Use it when you want to:**

- Triage an unknown 32-bit Windows PE in an isolated VM and walk away with a one-page report (static headers + IOCs + ATT&CK techniques + capa capabilities + YARA hits) in under a minute.
- Build YARA / capa rules from observed strings, API call patterns, and unpacked memory snapshots -- the mid-emulation YARA pass scans guest memory every 200 steps so signatures that only exist after unpacking still fire.
- Research sandbox-evasion responses interactively. The Anti-anti-emulation panel exposes 14 toggleable evasions (`IsDebuggerPresent`, `CheckRemoteDebugger`, `NtQueryInfoProcess`, `CPUID` hypervisor leaf, `RDTSC` synthetic clock, `GetTickCount/64`, `GetSystemFirmwareTable`, sandbox username/computer-name spoofing, `Sleep` / `NtDelayExecution` clamping, `NtSetInformationThread::ThreadHideFromDebugger`, `OutputDebugString` log-only) so you can flip a knob and re-run without rebuilding.
- Drop ATT&CK Navigator JSON layers straight into your team's existing detection-engineering pipeline.
- Generate reproducible, exit-coded JSON reports via the headless `malemu-cli.exe` for CI gating, SOC automation, or batch-triage scripting.

**Don't use it when you want to:**

- Replace a commercial behavioral sandbox (Joe Sandbox / Cuckoo / VMRay / Hatching). Different scope, different scale, different threat model.
- Emulate arbitrary 64-bit malware end-to-end -- x64 emulation works on the bundled samples and on `/MD` MSVC PEs that get past CRT init, but is not yet a guarantee on every x64 binary you'll see in the wild. See [Limitations](#limitations) below.
- Analyse .NET / managed PEs (detection only, no CLR emulation), MinGW / Clang-built PEs (untested), drivers / kernel-mode binaries (out of scope), or ARM64 binaries.

If your workflow is in the first list, MalEmu is genuinely useful today. If it's in the second list, it's the wrong tool -- not a tooling-quality issue, a scope issue.

---

## Status (v0.7.0-rc.1)

| Area                                  | State                                  |
|---------------------------------------|----------------------------------------|
| 32-bit PE static analysis             | Working                                |
| 32-bit Unicorn emulation              | Working                                |
| 64-bit Unicorn emulation -- `/MD` CRT | Working (PR4 + PR6.x)                  |
| 64-bit Unicorn emulation -- `/MT` CRT | **Working for analysis (v0.6.0-rc.4)** -- trampoline arg-safety gate carries `StaticCrtX64` past CRT-init through 200+ user APIs; CLI may exit with `STATUS_ACCESS_VIOLATION` at process teardown after `main()` returns (`--report` JSON is flushed first) |
| Win32 API hook coverage               | ~90 functions                          |
| String / IOC scraping                 | Heuristic                              |
| MITRE ATT&CK auto-mapping             | Working (PR5, 59 techniques in `attack_map.json` v15.1) |
| Navigator layer export                | Working (PR5)                          |
| capa-style capability detection       | **Working (PR7.0 / v0.7.0-rc.1)** -- 803 rules compiled from Mandiant [capa-rules v9.4.0](https://github.com/mandiant/capa-rules/releases/tag/v9.4.0) (239 upstream rules skipped as dynamic-only or reduced-to-empty under MalEmu's static-trace observability) |
| YARA pre + mid emulation              | Working (PR6.1)                        |
| Bundled YARA content                  | 4-rule starter pack (`MalEmu/data/yara/malemu_basic.yar`); an optional **19,063-rule** community corpus (signature-base + yara-rules + bartblaze) is **fetched on demand** by `tools/fetch_yara_corpus.ps1` into `external/yara-corpus/` (gitignored, mixed upstream licenses); loads + executes end-to-end (PR6.x); **no positive-control yet** |
| Headless CLI (`malemu-cli`)           | Working (PR6.1) -- v0.6.0-rc.4 added `_set_se_translator` SEH wrapper for catchable host-trampoline crashes (`__fastfail` is still uncatchable by design) |
| .NET / managed PEs                    | Detection only -- no CLR emulation     |
| MinGW / Clang-built PEs               | Untested                               |
| Real packed-malware samples           | Untested (synthetic XOR-unpacker only) |
| Sigma export                          | Planned (PR6.2)                        |
| STIX 2.1 / MISP export                | Planned (PR6.3)                        |
| Docker image                          | Planned (PR6.4)                        |

See [ROADMAP.md](ROADMAP.md) for the full plan and
[docs/cli.md](docs/cli.md#limitations-v060-rc4) for the exhaustive
limitations list.

### Production readiness

This is a **release-candidate**, not a production v1.0. Concretely:

- It is safe to **publish as `v0.7.0-rc.1` with a clear "release
  candidate" banner** -- the test suite is green (236/236 on x64
  Release with 7 documented skips for x86-only / TLS / C++ EH gaps;
  234/234 on x86 Release with 10 documented skips for x64-only tests),
  the YARA pipeline is validated against ~19,000 community rules, and
  the documentation is honest about scope.
- v0.7.0-rc.1 is a **GUI-focused rc** on top of v0.6.0-rc.4: the
  emulation-log path no longer blocks the GUI thread under heavy API
  traffic (the `(Not Responding)` title bar that used to appear after
  a few hundred API calls is gone), the Disassemble button works
  again on the contiguous-hex form `B8 02 00 00 00` produced by the
  Assemble button, the side-panel listboxes (CAPA / YARA / ATT&CK)
  scroll horizontally so long capability lines are readable, dark
  mode covers the PE info / Detection Layers / static labels / edit
  boxes / listboxes / checkbox text, and the ATT&CK panel no longer
  visually overlaps the Detection Layers stack. Engine-side
  functionality is unchanged from v0.6.0-rc.4.
- It is **not yet appropriate to advertise as "works with any
  `.exe`."** The "Sample compatibility" table in
  [`docs/cli.md`](docs/cli.md#limitations-v060-rc4) lists the PE
  flavors that work today (native MSVC `/MD` and `/MT` x64, MSVC `/MD`
  x86) and the ones that do not (C++ exceptions / VCRUNTIME140 RTTI,
  TLS callbacks, .NET, MinGW/Clang, real packers, drivers, ARM64).
- It has had **no third-party security audit, no fuzzing, no code
  signing**, and the host process is in the blast radius if a
  malformed PE crashes a trampoline. Always run on isolated analysis
  hardware -- see [`SECURITY.md`](SECURITY.md).

---

## Quick start (Windows)

Prerequisites:

- Visual Studio 2022 (Desktop C++ workload) or the Build Tools equivalent
- CMake >= 3.21 (bundled with VS 2022)
- A vcpkg checkout, with `VCPKG_ROOT` set in your environment

```powershell
git clone https://github.com/0xMohammedHassan/MalEmu.git
cd MalEmu

# One-time: bootstrap vcpkg if you don't already have one
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = "C:\vcpkg"

# Configure + build the 32-bit Release preset (CLI + GUI in one go)
cmake --preset windows-x86-release
cmake --build --preset windows-x86-release

# Launch the GUI
.\build\windows-x86-release\bin\Release\MalEmu.exe

# Or run the headless CLI against the bundled HelloLoop sample
.\build\windows-x86-release\bin\Release\malemu-cli.exe `
    .\build\windows-x86-release\bin\Release\HelloLoop.exe `
    --yara-rules .\build\windows-x86-release\bin\Release\data\yara `
    --report report.json --pretty --quiet
```

The headless CLI is the same engine, no GUI, deterministic exit codes for CI gating. `malemu-cli --help` lists every flag with its default and a one-line description:

<p align="center">
  <img src="assets/screenshot_cli.png" alt="malemu-cli --help output, showing the headless runner's flags including --sample, --max-instructions, --timeout-seconds, --yara-rules, --yara-best-effort, --no-trampoline-arg-safety, --report, --attack-navigator, --attack-fail-threshold, and --cap-fail-threshold." width="80%">
  <br>
  <sub><i>The headless <code>malemu-cli.exe</code> built-in help. Full argument reference, exit-code contract, and <code>--report</code> JSON schema live in <a href="docs/cli.md">docs/cli.md</a>.</i></sub>
</p>

Three other build paths -- "Open Folder" in Visual Studio, generating a `.sln`, and CI/headless -- are documented in [docs/BUILDING.md](docs/BUILDING.md). The CLI's full argument reference, exit codes, and `--report` schema live in [docs/cli.md](docs/cli.md).

---

## What's in the box

- **Static PE analyzer** -- DOS / NT / optional headers, sections, imports, exports, security flags (ASLR, DEP/NX, SafeSEH, CFG), entry point sanity checks, packer hints.
- **Unicorn-powered emulator** -- loads a 32-bit or 64-bit PE into a synthetic Windows process, simulates `kernel32.dll` / `user32.dll` / `ws2_32.dll` / etc., resolves imports, applies relocations, and runs from the entry point.
- **API hook layer** -- ~90 Win32 functions are intercepted; arguments and return values are decoded into human-readable lines (filenames, registry paths, URLs, allocation sizes, ...).
- **Multi-layer string / IOC scraper** -- initial memory scan, runtime hook decoding, periodic scans during execution, stack scraping, and heap allocation tracking. Catches URLs, IPs, domains, file paths, registry keys, mutex names, and a few crypto-wallet patterns.
- **MITRE ATT&CK auto-mapping** -- declarative `attack_map.json` (versioned against MITRE ATT&CK v15.1) maps API calls, IOC types, and registry-write patterns to ATT&CK techniques. **59 techniques ship out of the box**, each with one or more multi-indicator triggers (api_call / api_sequence / ioc_kind / string_substring / registry_write). The full upstream technique list (637 techniques) is also vendored at `external/mitre/techniques.csv` for analyst reference. Live "ATT&CK Techniques" GUI panel + Navigator layer export. See [docs/attack_mapping.md](docs/attack_mapping.md).
- **capa-style capability detection** -- a hand-written evaluator (`MalEmu/src/engine/capa_detector.cpp`) walks the same `EngineEvent` stream as the ATT&CK detector and evaluates a declarative rule pack at `MalEmu/data/capa_rules.json`. The pack is **803 rules**, compiled offline by `tools/convert_capa_rules.py` from a pinned [`capa-rules v9.4.0`](https://github.com/mandiant/capa-rules/releases/tag/v9.4.0) (commit `2af9fbf`); 239 upstream rules are skipped because they require dynamic features MalEmu's live trace cannot observe (177) or reduce to nothing after MalEmu's static-trace projection (62). Each fired capability carries the upstream rule's ATT&CK + MBC cross-references straight into the report and the GUI's "CAPA Capabilities" panel. CLI gating via `--cap-fail-threshold`. See [docs/capa_mapping.md](docs/capa_mapping.md).
- **YARA pre + mid emulation scanning** -- libyara compiled in via vcpkg. The pre-emu pass runs against the raw PE bytes; the mid-emu pass walks `uc_mem_regions` every 200 emulation steps to catch signatures that only exist after unpacking. The repo ships a **4-rule starter pack** at `MalEmu/data/yara/malemu_basic.yar` (PE MZ sanity check, MSVC Rich-header signal, PowerShell `-EncodedCommand` cmdline, HKCU Run-key persistence path) that the binary auto-loads from `bin/<config>/data/yara/`. For broader coverage, run `tools/fetch_yara_corpus.ps1` to **fetch on demand** an optional community corpus into `external/yara-corpus/` (gitignored): 1,419 files containing 19,063 individual rules, drawn from [Florian Roth's signature-base](https://github.com/Neo23x0/signature-base) (743 files, DRL 1.1), the [Yara-Rules community pack](https://github.com/Yara-Rules/rules) (566 files, GPL-2.0), and [BartBlaze's rules](https://github.com/bartblaze/Yara-rules) (110 files, MIT). Point `--yara-rules` at the corpus path (or any directory of your own) for non-starter work. Live "YARA Matches" GUI panel + report-side `yara_matches[]`. See [docs/yara_integration.md](docs/yara_integration.md) and [docs/yara_corpus_coverage.md](docs/yara_corpus_coverage.md) for licensing notes.
- **Headless CLI (`malemu-cli.exe`)** -- same engine, no GUI. Emits unified JSON reports + Navigator layers, with deterministic exit codes for CI gating. See [docs/cli.md](docs/cli.md).
- **Built-in disassembler / assembler** -- Capstone for `bytes -> asm`, Keystone for `asm -> bytes`.
- **Live GUI** -- dark-theme RichEdit panes for the disassembly, log, IOC list, ATT&CK and YARA panels, plus a GDI+ call-flow graph; auto-saves the emulation log as you go.

A long-form walkthrough of every panel and hook category lives in [docs/FEATURES.md](docs/FEATURES.md) (the original PolyTest README, kept as a reference inventory).

---

## Limitations

Honest list, kept current with each rc. The exhaustive per-PE-flavor table is in [`docs/cli.md`](docs/cli.md#limitations-v060-rc4); this section calls out what an analyst will hit in practice.

**Engine / emulation:**

- **64-bit emulation is partial.** The bundled `HelloLoop64.exe` and `InjectorSim64.exe` work end-to-end; many real-world x64 PEs hang inside CRT initialization (tracked in [ROADMAP.md](ROADMAP.md) as item 4.4). v0.6.0-rc.4's trampoline arg-safety gate moved `/MT` static-CRT samples like `StaticCrtX64.exe` out of the "crashes today" bucket but did not generalize to every x64 binary.
- **Cooperative cancellation is incomplete.** Clicking **Stop**, **Detach PE**, or **Clear All** while emulation is mid-run will, in some code paths, fail to honor the stop signal within 5 seconds and surface a `MalEmu engine compromised` dialog. The thread is then abandoned and the process should be relaunched before loading another sample. Tracked as the PR3.5 / PR4 follow-up.
- **No real-malware corpus runs.** The sample suite is synthetic (`HelloLoop`, `InjectorSim`, an XOR-unpacker fixture). The YARA pipeline is validated against ~19k public rules but with no positive control on confirmed malware yet.
- **No third-party security audit, no fuzzing, no code signing.** A malformed PE crashing a trampoline still puts the host process in the blast radius. Always run inside a snapshot-revertable, network-isolated VM. See [`SECURITY.md`](SECURITY.md).

**GUI:**

- **The GUI is a hand-rolled Win32 v1.** Fixed-pixel layout with no `WC_TABCONTROL` refactor yet (deferred per ROADMAP 5.5). On HiDPI hosts above 150% scaling, some labels may wrap into adjacent panels.
- **Dark mode covers RichEdits, listboxes, static labels, edit boxes, the main background, and AAP / Auto-Save / Dark-Mode checkbox text.** Push buttons (Open PE / Detach / Start Emulation / etc.) intentionally keep the system theme -- themed Win32 buttons ignore `WM_CTLCOLORBTN` and owner-drawing them introduces focus / hover bugs. Same compromise VS Code, Sublime Text, and most partial-dark Win32 apps make.
- **System dialogs stay system-themed.** `MessageBox` popups, `GetOpenFileName` / `GetSaveFileName` pickers, and the Call Flow Graph window do not follow the Dark Mode toggle.
- **Dark Mode preference does not persist across launches.** The checkbox always starts unchecked.
- **The combo dropdown filter** (`All / Network / File / ...`) may show a light closed state even in Dark Mode -- Win32 combo internals are a known dark-mode pain point.

**Coverage:**

- **.NET / managed PEs** -- detection only, no CLR emulation.
- **MinGW / Clang-built PEs** -- untested.
- **Drivers / kernel-mode binaries** -- out of scope.
- **ARM64 binaries** -- not supported.

If you hit something that isn't on this list, open an issue -- we'd rather grow the list honestly than have analysts discover gaps mid-investigation.

---

## Documentation map

| File | What it covers |
|------|----------------|
| [docs/BUILDING.md](docs/BUILDING.md)         | Build matrix (CMake preset, VS Open Folder, generated `.sln`, CI), prerequisites, troubleshooting |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | High-level component diagram and where things live in `MalEmu/src/` |
| [docs/FEATURES.md](docs/FEATURES.md)         | Detailed inventory of current features (verbatim from the legacy README) |
| [docs/attack_mapping.md](docs/attack_mapping.md) | How `attack_map.json` works -- indicator kinds, dedup rules, adding a new technique |
| [docs/capa_mapping.md](docs/capa_mapping.md)     | How capa rules are converted from upstream YAML to MalEmu JSON (`tools/convert_capa_rules.py`), the JSON schema, supported features and known skips, and how a fired capa rule cross-references ATT&CK + MBC |
| [docs/yara_integration.md](docs/yara_integration.md) | YARA pre + mid-emulation scanning, GUI panel, headless wiring, the 4-rule starter pack at `MalEmu/data/yara/malemu_basic.yar`, and the optional on-demand community corpus under `external/yara-corpus/` (fetched by `tools/fetch_yara_corpus.ps1`) |
| [docs/cli.md](docs/cli.md)                   | `malemu-cli.exe` argument reference, exit codes, `--report` schema, CI examples |
| [ROADMAP.md](ROADMAP.md)                     | Versioned PR-by-PR plan with code mockups for hashes, ATT&CK mapping, YARA, Sigma, STIX, MISP, and CLI |
| [SECURITY.md](SECURITY.md)                   | Vulnerability disclosure policy + malware-handling safety notice |
| [CONTRIBUTING.md](CONTRIBUTING.md)           | How to send a PR |
| [CHANGELOG.md](CHANGELOG.md)                 | Release notes |

---

## Safety notice

MalEmu emulates code inside Unicorn, so the target binary's instructions never execute natively on your CPU. Hooked APIs return plausible mock values rather than touching your filesystem, network, or registry. **However**, MalEmu is alpha software, the host process still loads the sample's bytes into memory, and the Win32 environment simulation is not a substitute for a hardened analysis VM.

**Always run MalEmu on dedicated, network-isolated analysis hardware (or a snapshot-revertable VM) when handling unknown samples.** See [SECURITY.md](SECURITY.md) for details.

---

## License

MalEmu's source code is licensed under [Apache-2.0](LICENSE).

MalEmu links against [Unicorn](https://www.unicorn-engine.org/) and [Keystone](https://www.keystone-engine.org/), both of which are GPLv2. Distributed binaries are therefore covered by GPLv2 obligations -- see [NOTICE](NOTICE) for the combined-distribution explainer.
