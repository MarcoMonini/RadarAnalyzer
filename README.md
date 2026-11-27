<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:001A12,100:0B6E4F&height=180&section=header&text=RadarAnalyzer&fontSize=48&fontColor=ffffff&desc=Raw%20X-band%20radar%20data%20%7C%20pulse%20compression%20%E2%86%92%20antenna%20beamwidth%20%E2%86%92%20PDF%20test%20report&descSize=15&descAlignY=72" />

<a href="https://git.io/typing-svg"><img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=600&size=20&pause=1000&color=7CFFA0&center=true&vCenter=true&width=720&lines=ADC+%E2%86%92+fs%2F4+demod+%E2%86%92+Remez+FIR+%E2%86%92+FFT+matched+filter;376+reference+chirps%2C+1%E2%80%9381+%C2%B5s%2C+12.5+%2F+25+%2F+50+MSPS;Beamwidth+at+-3+%2F+-6+%2F+-10+%2F+-20+dB+from+64+triggers;OK+%2F+RISERVA+%2F+NO+%E2%86%92+a+two-page+PDF+test+report;Qt+5.15+%C2%B7+Qt+Charts+%C2%B7+FFTW3+%C2%B7+C%2B%2B11" /></a>

![Qt](https://img.shields.io/badge/Qt-5.15-41CD52?style=for-the-badge&logo=qt&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-11-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![FFTW](https://img.shields.io/badge/FFTW-3-8A2BE2?style=for-the-badge)
![Windows](https://img.shields.io/badge/Windows-0078D6?style=for-the-badge&logo=windows&logoColor=white)

<p>
  <img src="https://img.shields.io/badge/Qt_Charts-41CD52?style=flat-square&logo=qt&logoColor=white" />
  <img src="https://img.shields.io/badge/Qt_Creator-41CD52?style=flat-square&logo=qt&logoColor=white" />
  <img src="https://img.shields.io/badge/MinGW_8.1-64--bit-1F6FEB?style=flat-square" />
  <img src="https://img.shields.io/badge/qmake-555555?style=flat-square" />
  <img src="https://img.shields.io/badge/zlib-555555?style=flat-square" />
  <img src="https://img.shields.io/badge/7--Zip-000000?style=flat-square" />
  <img src="https://img.shields.io/badge/QPrinter-PDF-B30B00?style=flat-square&logo=adobeacrobatreader&logoColor=white" />
  <img src="https://img.shields.io/badge/License-MIT-yellow?style=flat-square" />
</p>

</div>

## 🎯 What this is

**A desktop tool that turns raw radar recordings into an antenna acceptance verdict.** An X-band
radar records 64 triggers of raw ADC samples while the antenna sweeps across a fixed point target at
a known range. RadarAnalyzer demodulates every trigger, compresses the chirp against its reference
pulse, finds the target, and measures the horizontal beam it traced. It then checks the result
against the antenna's reference and prints a test report.

**One folder per channel, one verdict per antenna.** A test session is a tree of folders, one per
transmit frequency. The tool walks the tree, measures each channel, caches the result next to the
data, asks an operator to judge the sidelobes, and produces a two-page A4 PDF. The PDF covers the
beamwidth, echo level, VSWR, sidelobes, main-bang desaturation, the squint across the band and the
best solid-state channel combinations.

<div align="center">

| 16 translation units | ~7,500 lines of C++ | 376 reference chirps | 64 triggers per file | 16,384 counts per turn |
|:---:|:---:|:---:|:---:|:---:|
| **qmake · Qt 5.15** | **Qt Charts for every plot** | **1 µs → 81 µs** | **corrupted below 63** | **0.022° per count** |

</div>

## 🧱 The application

The analyzer is one widget, `Analizer`, promoted into an otherwise empty `MainWindow`. It takes an
optional directory, target and antenna in its constructor and calls `automaticStart()` with them, so
another program can launch it straight onto a fresh recording.

```
main.cpp, mainwindow.*      the shell: a QMainWindow holding one Analizer widget
Analizer/
├── analizer.*              folder browser, file table, threading, the whole workflow
├── trigger.*               one trigger: demodulation, filtering, matched filter, noise
├── ilafile.*               one recording: 64 triggers → peak, beamwidths, RT60, coherent integration
├── channel.*               one frequency: the median of its good recordings, writes riepilogo.txt
├── *view.*                 one window per question (file, compression, channel, sidelobes, report)
├── mapwidget.*             the trigger × range heat map, with three palettes and a drag-to-zoom
└── chart.*, chartview.*    a QChartView with box zoom, pan, keyboard zoom and reset
impulsi_di_riferimento/     the reference pulses (gitignored, see Build)
antenne.txt                 antenna models and their acceptance thresholds
```

<details>
<summary><b>Module map</b></summary>

| Module | Role |
|---|---|
| `Analizer` | Opens a folder and fills the table. Each row is a zip, a sub-folder or an ADC `.txt`. Picks the action from what the folder holds: unzip everything, analyze the files here, or analyze every sub-folder. Runs the heavy part on a `QThread` with a progress bar and a STOP button. |
| `Trigger` | A single pulse repetition. Raw ADC row in, I/Q, magnitude and compressed magnitude out, plus the clutter level around the target. |
| `ILAFile` | A whole recording. Re-spaces the encoder stamps, picks the strongest trigger, interpolates the peak, measures the beam at four levels, and integrates coherently across triggers. |
| `Channel` | Every recording at one frequency. Keeps those within 6 dB of the strongest and takes the median of each metric. |
| `ChannelReport` | One row of the final summary: frequency, chirp, span, level, VSWR, BW −3 dB, centre, sidelobes, main bang. |
| `FileView` | The uncompressed view of a recording: heat map, ADC traces (or the RT60 curve), magnitude vs trigger, I/Q/M of any trigger. |
| `CompressionView` | The same recording after the matched filter: heat map, slow-time cut at any range cell, fast-time cut at any trigger. |
| `ChannelView` | BW −3 dB against signal level, and level / clutter / S/N, for every recording in a channel. |
| `SidelobesView` | Steps through a channel's recordings for an operator to mark the sidelobes OK or NO. |
| `ReportView` | Four charts across the band and the PDF test report. |
| `MapWidget` | 64 rows × up to 131,072 range cells, noise-subtracted and painted through a 256-entry palette. |
| `ChartView`, `Chart`, `Callout` | Interaction on top of Qt Charts. `Callout` comes from the Qt Charts examples. |

</details>

## 📡 From ADC to beamwidth: the signal chain

Each line of an ADC file is one trigger: its encoder count, then the raw samples. `Trigger` takes it
through six steps.

```
raw ADC ── median bias ── fs/4 demod ── Remez FIR ── decimate ── desaturate ── FFT matched filter
                                                                                      │
          beamwidth ◄── parabolic peak ◄── strongest trigger ◄── clutter (median) ◄───┘
```

1. **Bias.** The median of the row, subtracted from every sample.
2. **Digital down-conversion at fs/4.** Samples come in the order I, Q, −I, −Q, so demodulation is
   a sign flip and a de-interleave. No mixer, no NCO.
3. **Remez low-pass.** A symmetric FIR designed for the output rate: 16 taps at 50 MSPS, 32 at 25,
   64 at 12.5. The coefficients are hard-coded, one set for I and one for Q.
4. **Decimation** to the rate in the file name, by plain sample dropping after the filter.
5. **Desaturation.** The first 300 samples (scaled by rate) are replaced with ±20-count noise, so the
   transmitter leakage does not dominate the correlation.
6. **Matched filter in the frequency domain.** FFT of I + jQ, a bin-by-bin product with the
   reference, inverse FFT. The reference files already hold the filter spectrum, one complex bin
   per sample, as 18-bit two's complement. Compression runs only when the reference length equals the
   record length, which is why references are catalogued by record size (1K–16K).

**Where to look for the peak.** The compressed echo moves away from the range gate by an amount that
depends on how the correlator is configured. That configuration is a character in the waveform code:
`N` adds τ·fs, `P` adds τ·fs + 1000, `z` adds 1.7·τ·fs, and anything else adds 2·τ·fs. The result
wraps around the record length, because the correlation is circular. The search window is ±300
samples around that point. Once the strongest trigger is known, every trigger is cut to ±50 samples
around the same cell.

**Range gate.** For a target at *d* metres, the gate centre is `d·fs/150 + 2·fs` samples: 150 m per
µs of round trip, plus a fixed 2 µs system delay. The gate opens one pulse length earlier, with a
300-sample margin on each side. Clutter is the median magnitude 200–1,600 samples past the gate, or
before it if the record is too short.

## 📐 Measuring the beam

- **Azimuth from the encoder.** The encoder gives 4,096 × 4 = 16,384 counts per turn. Duplicate stamps
  are nudged by half a count. The stamps are then re-spaced evenly between the first and the last;
  the code calls this a pseudo-Kalman filter.
- **The level is in dB/2.** The echo crosses the antenna twice, so the two-way pattern in dB is
  twice the one-way pattern. Every level is halved before thresholds are applied, so the −3 dB
  width is the one-way beam.
- **Sub-trigger peak.** A parabola through the strongest trigger and its two neighbours gives the
  vertex: the beam centre and its level.
- **Four widths.** −3, −6, −10 and −20 dB, each found by walking out from the peak and linearly
  interpolating the two crossings. Uncompressed and compressed widths are computed separately; a
  compressed file reports the compressed ones.
- **Derived numbers.** Span (the sweep width), offset of the centre from mid-sweep, RPM from PRF ×
  span, and, in the report, **squint** as the centre shift across the band, in °/200 MHz.
- **Coherent integration.** At the peak range cell, a slow-time FFT across the 64 triggers finds the
  Doppler peak. The triggers are de-rotated by that frequency and averaged five at a time. The result
  is drawn behind the slow-time cut as a grey reference curve.
- **Corrupted** means fewer than 63 triggers, or a −3 dB width below 0.1°. Corrupted files turn red
  in the table, are unchecked, and are left out of every median.

## 💥 Main-bang desaturation

A recording whose pulse field is `50N` (a 50 ns pulse, no target gate) measures how fast the receiver
recovers from its own transmitter. Two inputs feed the measurement:

- **The curve:** the median across triggers of the magnitude from sample 90 to 400.
- **The threshold:** the noise floor (median of each trigger's last 400 samples) + 16.5 dB.

The curve is smoothed with a zero-phase IIR: a single pole at e^(−1/6), run forward and then
backward. The desaturation distance is the first sample below the threshold × 3 m, because one
sample at 50 MSPS is 3 m of range. It appears as `RT60` in the table and as *Desat. P0* in the report.

## 🗂️ Data on disk

**File names carry the parameters.** Fields are underscore-separated: date `DDMMYY`, time `HHMMSS`,
frequency, pulse width (`7U` = 7 µs, `50N` = 50 ns), record length (`8K`), sample rate, the waveform
code and the PRF. A folder is one channel. Its frequency gives the channel number as
`(f − 9315) / 20`.

**Reference pulses** live in `impulsi_di_riferimento/` as
`P1_<width>_<length>_<MSPS>_<MHz>_<code>_mem_RIF_{I,Q}.txt`. That is 376 I/Q pairs: chirps from 1 to 81
µs, linear (`L…`) and non-linear (`NL…`) FM, 1K to 16K long, at 12.5, 25 and 50 MSPS, plus a few
plain short pulses. The tool picks the one whose name matches the recording.

**Each folder caches its own results.** Re-opening a session does not re-read 64 × N triggers.

| file | written by | holds |
|---|---|---|
| `riepilogo.txt` | `Channel::writeReport` | one row per kept recording, then a `DATI_…` line with the channel medians. A sub-folder that has one is skipped on *Summary*. |
| `vswr.txt` | the recorder | the `vswr` value for that channel |
| `guida.txt` | `ReportView` | the report metadata as JSON (waveguide S/N, system S/N, P/N, operator, test type and number, notes), prefilled next time |
| `table.txt` | *Export Table* | the file table, tab-separated |
| `screnshot.png`, `echo.png` | `ReportView`, `CompressionView` | the two images on page 2 of the PDF |

## ✅ Verdicts and the test report

**Thresholds come from `antenne.txt`**, one antenna model per line: reference −3 dB width, tolerance,
and a fourth value read as the main-bang limit. VSWR thresholds are fixed in `trigger.h`.

| check | OK | RISERVA | NO |
|---|---|---|---|
| BW −3 dB, floored to 0.01° | ≤ ref + tol | ≤ ref + 2·tol | above |
| VSWR | ≤ 1.32 | ≤ 1.38 | above |
| Sidelobes (operator) | `ok` | | `no` |
| Desaturation, P0 channel only | ≤ limit | above | |

The overall result is **OK** only if every channel is OK, **NO** only if every channel is NO, and
**RISERVA** otherwise.

**Sidelobes are judged by a person.** A wide sweep (span ≥ 3°) at the same frequency is shown in
`SidelobesView`: the heat map, plus the slow-time cut with −20, −25 and −27 dB lines. The operator
clicks OK or NO per recording. The channel is NO when the NO votes outnumber the OK votes, and OK
otherwise, provided at least one OK was given. In the automatic flow the tool
opens the widest channel first; when that one fails, it moves to the next widest. The report then
folds the wide-sweep result and the `50N` desaturation into the narrow-sweep row of the same
frequency.

**Solid-state channel combinations.** A pulse train uses three channels, P0, P1 and P2. The report
lists every valid triplet over channels 0–9. A triplet is valid when the three are distinct, P1 is
exactly two channels from P0, P2 is at least two from both, and P0 sits above or below the other two.
Triplets are ranked by the sum of their three −3 dB widths plus desaturation ÷ (2 × the mean). The
standard combination 6-4-2 is shown first, then the best three OK combinations, topped up with
RISERVA ones. Two fixed checks follow: two regional channel plans (CH2/3/4 and CH6/7/8) and the two
magnetron frequencies.

**The PDF** is an A4 internal Test Data Report printed through `QTextDocument` → `QPrinter`.
- **Page 1:** header, the per-channel table and the configuration tables.
- **Page 2:** the report charts and the strongest echo.

The metadata is asked for in a short sequence of dialogs. The file goes to `./TDR/` with a name built
from the date, P/N, S/N, antenna model, waveguide and target, and Explorer opens it.

## 🖥️ The views

| window | opened by | shows |
|---|---|---|
| **FileView** | double-click on a `.txt` | heat map · ADC traces or RT60 curve · magnitude vs trigger with −3/−6/−10/−20 dB lines · I/Q/M of any trigger · level, clutter, S/N, bias, span, RPM, offset, PRF, four widths |
| **CompressionView** | same, if a reference was found | compressed heat map · slow-time cut at any range cell, with coherent integration · fast-time cut at any trigger · compressed widths |
| **ChannelView** | analyzing a folder | BW −3 dB vs level, with the reference band · level, clutter and S/N per recording |
| **SidelobesView** | analyzing a folder, compressed data | heat map and slow-time cut, prev/next, OK/NO, save |
| **ReportView** | *Summary* on a session | BW −3 dB, echo level, VSWR and desaturation across frequency, with threshold lines, then the PDF |

The file table colours each cell green, yellow or red against the selected antenna. Charts zoom with
a left-drag box or `+`/`−`, pan with a right-drag, reset on a left double-click and zoom out on a
right double-click. On the heat map, dragging across the range axis zooms into that slice.

## 🚀 Build and run

Reference toolchain: **Qt Creator 16.0.2, Qt 5.15.16, MinGW 8.1 64-bit**, on Windows.

```bash
qmake RadarAnalizer.pro
mingw32-make
```

| needs | why |
|---|---|
| Qt modules `core gui widgets charts printsupport` | declared in the `.pro` |
| Qt Data Visualization **headers** | `ilafile.cpp` includes them for a 3D map that is commented out. Nothing links against the module, but the includes must resolve. |
| FFTW 3 | `libfftw3.dll` is in the repository root, `fftw3.h` is in `Analizer/` |
| zlib | `-lz` |
| `ws2_32` | Windows only |

**Run it from the project folder.** `antenne.txt` and `impulsi_di_riferimento/` are opened with
relative paths, and the browser starts in `./ilaRecordings`.

**The reference pulses are not in the repository.** The 64 MB folder is gitignored. Without it,
recordings are still read and measured, but uncompressed: `parseChirpFile` logs that it found no
reference, and `CompressionView` never opens.

## 🔭 Open points

1. **The main-bang limit is always zero.** The fourth column of `antenne.txt` holds decimals
   (`3.12`, `2.12`, …), exactly 2.5 × the −3 dB reference. The code reads it with `toInt()`, which
   returns 0 for `"3.12"`. So the file table never flags desaturation; in the report every *Desat. P0*
   cell is yellow, and every P0 channel with a measured desaturation is RISERVA. The column's
   intended meaning has to be settled first.
2. **The parser touches the UI from a worker thread.** `parseFilesInOneDirectories` runs inside
   `QThread::create` and calls `changeTarget`, which sets spin boxes. Qt widgets are not thread-safe.
3. **Windows-only paths.** Extraction runs the bundled `7z.exe` from `./tmp`, *Export Table* opens
   Notepad, and the PDF opens in Explorer. A successful extraction **deletes the original `.zip`**.
4. **Two labels disagree with the code.** The magnetron row reads *9410 MHz* but checks 9415. The
   report note says *VSWR < 1.2*, but the thresholds are 1.32 / 1.38.
5. **Memory.** Every file, compression and sidelobes window holds a `double[64][131072]` map. That is
   64 MiB per window, plus 8 MiB in its `MapWidget`.
6. **No tests.** The DSP chain could be pinned by a recording and its expected widths, since every
   step is deterministic apart from the desaturation noise.
7. `Analizer/main.cpp` and `Analizer/mainwindow.*` are not in the `.pro`: they are left over from a
   standalone build of the widget.

## 📝 Conventions

Identifiers and comments mix English and Italian. Domain terms are in English (`pulseCompression`,
`coherentIntegration`, `beamWidth3`); decisions and workflow steps are in Italian (`ritaglia`,
`mediana`, `riferimento`, `tolleranza`, `interpolazione`). Verdict strings (`OK`, `RISERVA`, `NO`) and
report text are Italian, and the cached files depend on them. Step-by-step debug tracing is gated by
`#define PREVIEW` in `trigger.h`, off by default.

---

<div align="center">

**Marco Monini** · [LinkedIn](https://www.linkedin.com/in/marco-monini/) · [marco.monini98@gmail.com](mailto:marco.monini98@gmail.com)

*Built for antenna acceptance testing on a far-field range. Targets, thresholds and channel plans are
those of the original test bench.*

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:0B6E4F,100:001A12&height=100&section=footer" width="100%" />

</div>
