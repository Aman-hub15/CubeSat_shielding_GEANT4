# CubeSat Radiation Shielding Study (Geant4)

How much ionising dose does the electronics inside a 1U CubeSat receive in a 420 km, 51.6° orbit, and how much aluminium shielding does it need?

This project answers that with Geant4. It works in four steps:

1. Take the orbit-averaged radiation spectra from ESA's SPENVIS: trapped protons, trapped electrons and solar protons.
2. Fire them isotropically at a silicon "chip" sitting at the centre of an aluminium spherical shell.
3. Repeat for shell thicknesses from 0 to 10 mm.
4. Convert the deposited energy into the **mission dose in krad(Si)**. The result is the standard *dose-depth curve* used to choose shielding, and it is compared against SHIELDOSE-2.

```
 SPENVIS (orbit environment)            Geant4: cubesat_shield                    Python analysis
 ┌──────────────────────────┐ spectra  ┌──────────────────────────────────┐ CSV  ┌──────────────────────────┐
 │ 420 km, 51.6°, N years   │ ───────► │ isotropic source on a sphere     │ ───► │ dose/primary × flux × πR²│
 │ AP-8/AE-8 (or AP-9/AE-9) │          │  → Al shell (thickness t)        │      │ → krad(Si) per mission   │
 │ solar proton fluence     │          │  → Si target (r = 2 mm)          │      │ → dose-depth curve       │
 │ SHIELDOSE-2 (reference)  │          │ score energy deposited in Si     │      │ → thickness for a limit  │
 └──────────────────────────┘          └──────────────────────────────────┘      └──────────────────────────┘
```

---

## 1. Folder structure

```
CubeSatShieldingG4/
├── CMakeLists.txt
├── cubesat_shield.cc            main(): run manager, physics list, UI
├── include/ , src/
│   ├── DetectorConstruction     Al shell + Si target, rebuilt when /shield/... changes
│   ├── DetectorMessenger        /shield/ commands
│   ├── PrimaryGeneratorAction   isotropic cosine-law source + spectrum sampling
│   ├── SourceMessenger          /source/ commands
│   ├── SpectrumSampler          tabulated spectrum → energies (pure C++, unit-tested)
│   ├── RunAction / RunMessenger dose per primary + error → CSV (/output/ commands)
│   ├── EventAction              energy deposited per event
│   ├── SteppingAction           collects energy deposited in the target
│   └── ActionInitialization
├── macros/
│   ├── vis.mac                  interactive geometry + tracks
│   └── validation.mac           100 MeV proton normalisation check
├── scripts/
│   ├── spectrum_tools.py        Python mirror of SpectrumSampler (same integral)
│   ├── prepare_spectra.py       SPENVIS files → clean spectrum / reference CSVs
│   ├── run_sweep.py             runs all sources × thicknesses from config.json
│   ├── analyze_dose.py          mission dose, dose-depth table and plot
│   ├── validate.py              checks the validation run against NIST PSTAR
│   └── test_sampler.cc          standalone unit test of the sampler (no Geant4)
├── spectra/                     your SPENVIS-derived inputs go here
├── results/                     CSV, macros, logs and plots are written here
└── config.json                  the study definition (sources, thicknesses, mission)
```

---

## 2. Physics and method

### 2.1 Why a sphere?
Dose-depth curves are normally quoted for the **centre of a spherical shield**. That's the "solid sphere" geometry in SHIELDOSE-2, the reference tool you'll compare against. A sphere gives every incoming direction the same shield thickness, so the curve depends only on thickness and not on how the spacecraft is laid out. The real CubeSat (walls, PCB stack, battery) adds shielding on top, so the spherical result is a conservative baseline for the design.

### 2.2 The source: an isotropic field
In orbit, trapped and solar particles arrive from every direction equally (*omnidirectional flux* Φ, in cm⁻² s⁻¹). To reproduce that inside a sphere of radius R just outside the shield:

- pick a **uniform random point** on the sphere;
- send the particle **inward** with a **cosine-law** angle α to the inward normal: cos α = √u, where u is a uniform random number.

That is exactly the set of particles crossing the sphere in an isotropic field, so the flux inside is isotropic.

### 2.3 Normalisation: from "dose per primary" to krad per mission
In an isotropic field with omnidirectional flux Φ, the number of particles entering a sphere of radius R per second is:

```
dN/dt = Φ · π R²
```

So N simulated primaries are equivalent to an exposure time of N / (Φ π R²). Geant4 gives the dose per primary, D₁ = (ΣE_dep / N) / m_target, which means:

```
Dose rate  [Gy/s]   = D₁ · Φ · π R²                    (trapped particles, Φ in cm⁻² s⁻¹)
Mission dose        = Dose rate · mission duration
Mission dose        = D₁ · Φ_mission · π R²            (solar protons, mission fluence in cm⁻²)
1 Gy = 100 rad
```

Φ is the integral of the spectrum over the simulated energy range. `spectrum_tools.py` computes it with *exactly* the same interpolation the C++ sampler uses, so the normalisation and the sampled particles always agree.

### 2.4 Spectrum interpolation and sampling
Between two table points the spectrum is a power law: a straight line in log-log space, the usual way to interpolate radiation-environment spectra. If one end of a segment is zero, that segment is treated as linear. Sampling takes two steps, each exact:
1. Choose a segment with probability proportional to its integral.
2. Invert the power-law CDF analytically inside that segment.

`scripts/test_sampler.cc` checks this against analytic results, and the C++ and Python versions agree to 10⁻¹².

### 2.5 Statistics
For each run, the code writes:
- the dose per primary;
- its **relative standard error**, computed from ΣE_dep and ΣE_dep² per event.

Aim for errors below about 5 % per point. Electrons behind thick aluminium are the hard case: the electrons themselves are stopped, and the remaining dose comes from bremsstrahlung photons, so those points need many more primaries. `events_per_mm` in `config.json` adds primaries in proportion to thickness.

### 2.6 Physics list
The default is **`FTFP_BERT_EMZ`**: standard hadronic physics with EM option 4, the most accurate standard electromagnetic set for dose. You can override it with `-p` (e.g. `QBBC_EMZ`). The production cut is 0.1 mm (`production_cut_mm`).

---

## 3. Requirements

- Geant4 **11.1 or newer**, with its data sets installed and the environment sourced (`source <geant4-install>/bin/geant4.sh`)
- CMake ≥ 3.16 and a C++17 compiler
- Python ≥ 3.9 with `numpy` and `matplotlib`

The project needs no extra Geant4 data beyond the standard sets.

---

## 4. Build

```bash
cd CubeSatShieldingG4
mkdir -p build && cd build
cmake ..
make -j4
```

To check the geometry interactively, run `./cubesat_shield` from `build/`. On WSL, if OpenGL fails, first run `export QT_XCB_GL_INTEGRATION=xcb_glx`. Batch mode never needs graphics.

**Optional: test the spectrum sampler on its own (no Geant4 needed):**
```bash
g++ -std=c++17 -O2 -Iinclude scripts/test_sampler.cc src/SpectrumSampler.cc -o test_sampler
./test_sampler          # should end with: ALL TESTS PASSED
```

---

## 5. Step 1: validate the normalisation (do this first)

```bash
cd build
./cubesat_shield -m macros/validation.mac -t 4
python3 ../scripts/validate.py validation_results.csv --pstar <value>
```

This fires 100 MeV protons at the unshielded 2 mm silicon sphere. Protons that energetic cross the small target in an almost straight line. The dose per unit fluence must therefore equal silicon's **mass stopping power**:

```
S/ρ [MeV cm²/g] = D₁ [Gy] × 6.2415×10⁹ × π R² [cm²]
```

Look up the electronic stopping power of **silicon at 100 MeV** in NIST PSTAR (https://physics.nist.gov/PhysRefData/Star/Text/PSTAR.html) and pass it as `--pstar`.

**What to expect:**
- **Measured hit fraction:** should match the expected (r_target/R)² ≈ 0.16.
- **Ratio Geant4/PSTAR:** within a few percent, usually slightly below 1, because some delta electrons escape the small target.

If the ratio is far off, something is wrong with the geometry, the source or the units. Fix it before running the full study.

---

## 6. Step 2: get the orbit environment from SPENVIS

SPENVIS (https://www.spenvis.oma.be) is free but needs an account. Menu names can differ slightly between SPENVIS versions.

1. **Create a project** and define the **trajectory**: circular orbit, altitude **420 km**, inclination **51.63°**, and your mission start and duration (e.g. 2 years). The duration must match `mission_years` in `config.json`.
2. **Trapped protons and electrons:** run the trapped-radiation models on that trajectory.
   - A common conservative choice is **AP-8 MIN** for protons and **AE-8 MAX** for electrons. AP-9/AE-9 is the modern alternative.
   - Download the **orbit-averaged spectrum** report, which has energy, integral flux and differential flux.
3. **Solar protons:** run a solar-particle fluence model (e.g. ESP-PSYCHIC) for the same mission and confidence level, and download the **mission fluence** spectrum.
4. **Reference (optional but recommended):** run **SHIELDOSE-2** with the solid-sphere geometry and a Si target. Download the dose-depth table.

**Convert the files.** First list the tables in each file to see which block and columns to use:

```bash
cd scripts
python3 prepare_spectra.py list  path/to/spenvis_tri.txt
```

Then extract the spectra. Units must be MeV and per MeV. The `--check-integral-col` option compares the file's own integral flux with the integral of the interpolated differential spectrum; differences of a few percent are normal.

```bash
python3 prepare_spectra.py spectrum path/to/spenvis_tri.txt --block 0 --energy-col 0 --flux-col 2 \
        --check-integral-col 1 --out ../spectra/trapped_protons.csv
python3 prepare_spectra.py spectrum path/to/spenvis_tri.txt --block 1 --energy-col 0 --flux-col 2 \
        --check-integral-col 1 --out ../spectra/trapped_electrons.csv
python3 prepare_spectra.py spectrum path/to/solar_file.txt  --block 0 --energy-col 0 --flux-col 1 \
        --integral --out ../spectra/solar_protons_mission.csv
python3 prepare_spectra.py reference path/to/shieldose_file.txt --block 0 --x-col 0 --y-col <total dose column> \
        --x-unit mm --y-unit rad --out ../spectra/shieldose2_reference.csv
```

**Options to know:**
- `--integral`: use when the column you pick is an *integral* spectrum. The script converts it to a differential one.
- `--energy-scale` and `--scale`: convert units, e.g. keV → MeV.
- `--x-unit g/cm2`: use when SHIELDOSE gives thickness as areal density.

---

## 7. Step 3: run the sweep

Edit `config.json` if needed: thicknesses, event counts, threads, mission duration. Then:

```bash
python3 scripts/run_sweep.py config.json --scale 0.01     # quick test: 1 % of the events
python3 scripts/run_sweep.py config.json                  # full study
python3 scripts/run_sweep.py config.json --only trapped_electrons   # rerun one source
```

**How the sweep runs:**
- Each source gets one macro (`results/macros/<label>.mac`). It initialises Geant4 once, then loops over the thicknesses.
- The log goes to `results/logs/<label>.log`.
- Each run appends one line to `results/dose_results.csv`. If you rerun, the analysis uses the latest line for each source and thickness.

**Timing:** use the quick test to estimate the full run time. Run time scales linearly with the number of events. If the relative errors in the CSV come out above about 5 %, especially for electrons at large thickness, increase `events` or `events_per_mm`.

---

## 8. Step 4: analyse

```bash
python3 scripts/analyze_dose.py config.json
```

**Outputs, all in `results/`:**
- **`dose_depth_table.csv`:** mission dose for each source and the total, with 1σ errors, against thickness and areal density.
- **`dose_depth_curve.png`:** the dose-depth curve, overlaid on SHIELDOSE-2 if you provided the reference file.
- **Terminal:** a summary table and the Geant4/SHIELDOSE-2 ratio. If you set `dose_limit_krad`, it also prints the **thickness needed** to stay below that limit.

**How to read the curve:**
- Behind thin shielding, the dose is usually dominated by **trapped electrons**. They are stopped within a few mm of aluminium, after which only their bremsstrahlung photons contribute.
- **Protons** are much more penetrating, so their curve is much flatter. Behind thicker shielding they usually dominate.
- Beyond a few mm, adding more aluminium buys little: the curve flattens. That's why CubeSats rarely use more than a few mm of shielding.

**Comparing with SHIELDOSE-2:** agreement within roughly ±20–30 % is a reasonable outcome. The two tools use different physics models and geometry approximations. A ratio far outside that range usually means a units problem in the spectra: per MeV vs per keV, or flux vs fluence.

**Setting `dose_limit_krad`:** take the total-dose tolerance of your components from their datasheets or radiation test reports, and include a safety margin.

---

## 9. Configuration reference (`config.json`)

| Key | Meaning |
|---|---|
| `executable` | path to `cubesat_shield`, relative to `config.json` |
| `threads`, `physics_list`, `production_cut_mm`, `seed` | Geant4 run settings |
| `output_csv` | results file; macros, logs and plots go to the same folder |
| `geometry` | shield/target materials (NIST names), cavity and target radii [mm] |
| `thicknesses_mm` | shield thicknesses to simulate (0 = unshielded) |
| `mission_years` | duration applied to `"kind": "rate"` sources |
| `sources[]` | `label`, `particle` (`proton`, `e-`, …), `spectrum` file, `kind` (`rate` = flux per second, `fluence` = per mission), `events`, `events_per_mm` |
| `shieldose_csv` | optional SHIELDOSE-2 reference (`thickness_mm,dose_rad`) |
| `dose_limit_krad` | optional limit; prints the thickness needed (`null` to skip) |

**Note:** the macros use paths relative to the results folder, because Geant4 commands can't take paths that contain spaces. Keep the project in a folder whose path has no spaces.

---

## 10. Geant4 UI commands

| Command | Description |
|---|---|
| `/shield/thickness <value> <unit>` | shell thickness (0 = no shield) |
| `/shield/material <NIST name>` | e.g. `G4_Al`, `G4_Ta`, `G4_W`, `G4_POLYETHYLENE` |
| `/shield/targetMaterial <NIST name>` | default `G4_Si` |
| `/shield/targetRadius`, `/shield/cavityRadius` | target and cavity radii |
| `/shield/print` | print geometry and target mass |
| `/source/particle <name>` | e.g. `proton`, `e-`, `alpha` |
| `/source/spectrum <file>` | two-column spectrum (MeV, per MeV); `none` = mono-energetic |
| `/source/monoEnergy <value> <unit>` | energy when no spectrum is loaded |
| `/output/file <file>`, `/output/label <text>` | CSV file and label written for each run |

---

## 11. Troubleshooting

| Symptom | Likely cause and fix |
|---|---|
| `Spectrum loaded ... integral` far from the SPENVIS integral flux | wrong column, an integral column read as differential (add `--integral`), or keV vs MeV |
| `WARNING: fewer than 100 events deposited energy` | not enough primaries for that thickness; raise `events` / `events_per_mm` |
| Large relative errors only for electrons at large thickness | expected (only bremsstrahlung gets through); add `events_per_mm` |
| `command not found` for `/source/...` | `/source` commands must come after `/run/initialize` (the generated macros already do this) |
| Interactive session hangs on WSL | use batch mode (`-m macro`), or set `QT_XCB_GL_INTEGRATION=xcb_glx` |
| Validation ratio far from 1 | check the geometry printout (target mass, source radius) and units before anything else |

---

## 12. Extensions

1. **Materials at equal mass:** compare aluminium with tantalum or tungsten (spot shielding) and polyethylene at the same areal density (g/cm²). This shows why high-Z shields help against electrons but produce more bremsstrahlung.
2. **Realistic geometry:** replace the sphere with a 1U frame (10 cm cube walls) and a PCB stack, and score the dose at the microcontroller's position.
3. **Single-event effects:** record the LET spectrum in the target to estimate upset rates.

---

## 13. CV line (fill in your numbers)

*Simulated the total ionising dose for a 1U CubeSat in a 420 km, 51.6° orbit with Geant4: SPENVIS trapped-proton, trapped-electron and solar-proton spectra, isotropic source, 0–10 mm Al dose-depth curve validated against NIST PSTAR and SHIELDOSE-2. Found that [X] mm Al keeps the [N]-year dose below [Y] krad(Si).*
