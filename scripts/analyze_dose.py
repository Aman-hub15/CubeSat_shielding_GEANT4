#!/usr/bin/env python3
"""
analyze_dose.py
---------------
Converts the Geant4 "dose per primary" results into mission doses and plots the
dose-depth curve.

Normalisation (isotropic source on a sphere of radius R, see PrimaryGeneratorAction):
    N primaries  <->  omnidirectional fluence  N / (pi R^2)
so with the spectrum's integral flux Phi [cm^-2 s^-1] the primaries arrive at a rate
    Ndot = Phi * pi R^2        [primaries / s]
and
    dose rate [Gy/s]  = dose_per_primary [Gy] * Phi * pi R^2
    mission dose      = dose rate * mission duration                  (kind = "rate")
    mission dose      = dose_per_primary * Phi_mission * pi R^2       (kind = "fluence")

Outputs (in the results folder)
    dose_depth_table.csv   dose per source and total vs thickness, with 1-sigma errors
    dose_depth_curve.png   dose-depth curve (+ SHIELDOSE-2 reference if provided)
    summary printed to the terminal, incl. the thickness needed for 'dose_limit_krad'

Usage
    python scripts/analyze_dose.py config.json
"""
from __future__ import annotations

import argparse
import csv
import sys
from collections import OrderedDict
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from run_sweep import load_config            # noqa: E402
from spectrum_tools import read_two_column    # noqa: E402

SECONDS_PER_YEAR = 365.25 * 86400.0
RAD_PER_GY = 100.0


def read_results(csv_path: str) -> dict:
    """Latest result per (label, thickness): later lines override earlier reruns."""
    latest: dict = OrderedDict()
    with open(csv_path, newline="", encoding="utf-8") as fh:
        for row in csv.DictReader(fh):
            key = (row["label"], round(float(row["shield_thickness_mm"]), 6))
            latest[key] = row
    return latest


def mission_dose_rad(row: dict, src: dict, integral: float, mission_years: float):
    """Mission dose [rad(Si)] and its 1-sigma error for one CSV row."""
    d_pp = float(row["dose_per_primary_Gy"])
    rel = float(row["dose_rel_error"])
    r_cm = float(row["source_radius_cm"])
    primaries = integral * np.pi * r_cm ** 2          # per second (rate) or per mission (fluence)
    if src["kind"] == "rate":
        dose_gy = d_pp * primaries * mission_years * SECONDS_PER_YEAR
    elif src["kind"] == "fluence":
        dose_gy = d_pp * primaries
    else:
        raise ValueError(f"source '{src['label']}': kind must be 'rate' or 'fluence'")
    dose_rad = dose_gy * RAD_PER_GY
    return dose_rad, dose_rad * rel


def thickness_for_limit(t_mm, dose_rad, limit_rad):
    """Smallest thickness at which the total dose falls below the limit (log-linear interpolation)."""
    t_mm, dose_rad = np.asarray(t_mm), np.asarray(dose_rad)
    if dose_rad[0] <= limit_rad:
        return float(t_mm[0])
    below = np.nonzero(dose_rad <= limit_rad)[0]
    if below.size == 0:
        return None
    j = below[0]
    t1, t2 = t_mm[j - 1], t_mm[j]
    d1, d2 = np.log(dose_rad[j - 1]), np.log(dose_rad[j])
    return float(t1 + (np.log(limit_rad) - d1) * (t2 - t1) / (d2 - d1))


def read_reference(path: str):
    t, d = [], []
    with open(path, encoding="utf-8") as fh:
        for line in fh:
            if line.startswith("#") or not line.strip():
                continue
            parts = line.strip().split(",")
            try:
                t.append(float(parts[0]))
                d.append(float(parts[1]))
            except (ValueError, IndexError):
                continue
    return np.array(t), np.array(d)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("config")
    ap.add_argument("--no-plot", action="store_true")
    args = ap.parse_args()

    cfg = load_config(Path(args.config))
    results_csv = cfg["output_csv"]
    if not Path(results_csv).is_file():
        sys.exit(f"No results yet: {results_csv}. Run scripts/run_sweep.py first.")
    out_dir = Path(results_csv).parent
    years = float(cfg.get("mission_years", 1.0))
    rows = read_results(results_csv)

    thicknesses = sorted(float(t) for t in cfg["thicknesses_mm"])
    per_source = OrderedDict()
    areal = {}
    for src in cfg["sources"]:
        spec = read_two_column(src["spectrum"])
        doses, errs = [], []
        for t in thicknesses:
            row = rows.get((src["label"], round(t, 6)))
            if row is None:
                doses.append(np.nan)
                errs.append(np.nan)
                continue
            d, e = mission_dose_rad(row, src, spec.integral, years)
            doses.append(d)
            errs.append(e)
            areal[t] = float(row["shield_areal_density_g_cm2"])
        per_source[src["label"]] = (np.array(doses), np.array(errs))

    complete = [lab for lab, (d, _) in per_source.items() if np.all(np.isfinite(d))]
    missing = [lab for lab in per_source if lab not in complete]
    if missing:
        print(f"NOTE: incomplete results for {missing}; they are left out of the total.")
    if not complete:
        sys.exit("No source has results for all thicknesses yet.")

    total = np.sum([per_source[lab][0] for lab in complete], axis=0)
    total_err = np.sqrt(np.sum([per_source[lab][1] ** 2 for lab in complete], axis=0))

    # ------------------------------------------------------------------ table
    table_path = out_dir / "dose_depth_table.csv"
    with open(table_path, "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh)
        header = ["thickness_mm", "areal_density_g_cm2"]
        for lab in per_source:
            header += [f"{lab}_krad", f"{lab}_err_krad"]
        header += ["total_krad", "total_err_krad"]
        w.writerow(header)
        for i, t in enumerate(thicknesses):
            line = [f"{t:g}", f"{areal.get(t, np.nan):.4g}"]
            for lab, (d, e) in per_source.items():
                line += [f"{d[i] / 1e3:.5g}", f"{e[i] / 1e3:.3g}"]
            line += [f"{total[i] / 1e3:.5g}", f"{total_err[i] / 1e3:.3g}"]
            w.writerow(line)

    # ------------------------------------------------------------------ summary
    print(f"\nMission duration for 'rate' sources: {years:g} years")
    print(f"{'Al [mm]':>8} " + " ".join(f"{lab[:18]:>18}" for lab in per_source) + f" {'TOTAL':>12}  [krad(Si)]")
    for i, t in enumerate(thicknesses):
        cols = " ".join(f"{per_source[lab][0][i] / 1e3:18.4g}" for lab in per_source)
        print(f"{t:8.2f} {cols} {total[i] / 1e3:12.4g} ± {total_err[i] / 1e3:.2g}")

    limit = cfg.get("dose_limit_krad")
    if limit:
        t_req = thickness_for_limit(thicknesses, total, limit * 1e3)
        if t_req is None:
            print(f"\nDose stays above {limit} krad even at {thicknesses[-1]} mm; extend the sweep.")
        else:
            print(f"\nThickness needed for a total mission dose below {limit} krad(Si): {t_req:.2f} mm")

    ref = None
    if cfg.get("shieldose_csv") and Path(cfg["shieldose_csv"]).is_file():
        ref = read_reference(cfg["shieldose_csv"])
        ref_interp = np.exp(np.interp(thicknesses, ref[0], np.log(np.clip(ref[1], 1e-30, None))))
        print("\nComparison with SHIELDOSE-2 (Geant4 / SHIELDOSE-2):")
        for t, g, s in zip(thicknesses, total, ref_interp):
            if ref[0].min() <= t <= ref[0].max():
                print(f"   {t:6.2f} mm : {g / s:6.2f}")

    print(f"\nTable written to {table_path}")

    # ------------------------------------------------------------------ plot
    if args.no_plot:
        return
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig, ax = plt.subplots(figsize=(9, 6))
    markers = ["o", "s", "^", "D", "v", "P"]
    for k, (lab, (d, e)) in enumerate(per_source.items()):
        ok = np.isfinite(d) & (d > 0)
        ax.errorbar(np.array(thicknesses)[ok], d[ok] / 1e3, yerr=e[ok] / 1e3, marker=markers[k % 6],
                    ms=5, lw=1.2, capsize=3, zorder=3, label=lab.replace("_", " "))
    ax.plot(thicknesses, total / 1e3, color="k", lw=2.5, alpha=0.45, zorder=2, label="Total (Geant4)")
    if ref is not None:
        ax.plot(ref[0], ref[1] / 1e3, "r--", lw=1.8, label="Total (SHIELDOSE-2)")
    if limit:
        ax.axhline(limit, color="tab:red", ls=":", lw=1.5, label=f"Dose limit ({limit} krad)")
    ax.set_yscale("log")
    ax.set_xlabel(f"{cfg['geometry']['shield_material'].replace('G4_', '')} shield thickness [mm]")
    ax.set_ylabel(f"Mission dose in Si [krad]  ({years:g} yr for trapped particles)")
    ax.set_title("CubeSat dose-depth curve (centre of a spherical shield)", fontweight="bold")
    ax.grid(True, which="both", alpha=0.35)
    ax.legend()

    # areal density per mm of shield [g/cm2 per mm], read from the Geant4 output
    k = np.median([areal[t] / t for t in areal if t > 0]) if any(t > 0 for t in areal) else None
    if k:
        sec = ax.secondary_xaxis("top", functions=(lambda x: x * k, lambda y: y / k))
        sec.set_xlabel("Areal density [g/cm²]")
    span = thicknesses[-1] - thicknesses[0]
    ax.set_xlim(thicknesses[0] - 0.03 * span, thicknesses[-1] + 0.03 * span)

    fig.tight_layout()
    png = out_dir / "dose_depth_curve.png"
    fig.savefig(png, dpi=150)
    print(f"Plot written to {png}")


if __name__ == "__main__":
    main()
