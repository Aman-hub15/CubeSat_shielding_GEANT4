#!/usr/bin/env python3
"""
prepare_spectra.py
------------------
Turns SPENVIS output files into the clean inputs this project uses.

SPENVIS text outputs contain several numeric tables separated by header lines.
This tool finds those tables, lets you see which is which, and extracts the one
you need.

Sub-commands
  list       Show every numeric table in a file with the header lines above it.
  spectrum   Extract one table as a two-column spectrum (energy MeV, differential
             value per MeV) for /source/spectrum. Can convert an integral spectrum
             to a differential one.
  reference  Extract a SHIELDOSE-2 dose-depth table (thickness, dose) for
             comparison in analyze_dose.py.

Examples
  python prepare_spectra.py list spenvis_tri.txt
  python prepare_spectra.py spectrum spenvis_tri.txt --block 0 --energy-col 0 \
         --flux-col 2 --out ../spectra/trapped_protons.csv
  python prepare_spectra.py spectrum spenvis_sef.txt --block 0 --flux-col 1 \
         --integral --out ../spectra/solar_protons_mission.csv
  python prepare_spectra.py reference spenvis_sho.txt --block 0 --x-col 0 \
         --y-col 5 --x-unit mm --y-unit rad --out ../spectra/shieldose2_reference.csv
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from spectrum_tools import Spectrum, write_two_column  # noqa: E402

_SPLIT = re.compile(r"[,\s;]+")
AL_DENSITY_G_CM3 = 2.699


# ----------------------------------------------------------------------------- parsing
def _parse_numeric(line: str):
    tokens = [t.strip().strip("'\"") for t in _SPLIT.split(line.strip()) if t.strip()]
    if not tokens:
        return None
    try:
        return [float(t) for t in tokens]
    except ValueError:
        return None


def numeric_blocks(path: str | Path, header_lines: int = 6):
    """Return [(header_lines, array)] for every run of numeric lines with equal width."""
    blocks, headers, rows = [], [], []
    width = None

    def close():
        nonlocal rows, width
        if rows:
            blocks.append((list(headers[-header_lines:]), np.array(rows, dtype=float)))
        rows, width = [], None

    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for raw in fh:
            vals = _parse_numeric(raw)
            if vals is None:
                close()
                if raw.strip():
                    headers.append(raw.rstrip("\n"))
                continue
            if width is not None and len(vals) != width:
                close()
            width = len(vals)
            rows.append(vals)
    close()
    return blocks


def _select(path, block):
    blocks = numeric_blocks(path)
    if not blocks:
        sys.exit(f"No numeric tables found in {path}")
    if not 0 <= block < len(blocks):
        sys.exit(f"Block {block} does not exist; the file has {len(blocks)} tables (0..{len(blocks)-1}).")
    return blocks[block]


# ----------------------------------------------------------------------------- commands
def cmd_list(args):
    blocks = numeric_blocks(args.file)
    if not blocks:
        print("No numeric tables found.")
        return
    for k, (hdr, arr) in enumerate(blocks):
        print(f"\n=== block {k}: {arr.shape[0]} rows x {arr.shape[1]} columns ===")
        for h in hdr:
            print(f"   | {h[:110]}")
        print(f"   first row: {arr[0].tolist()}")
        print(f"   last row : {arr[-1].tolist()}")


def integral_to_differential(e, integral):
    """j(E) = -dI/dE using the local log-log slope of the integral spectrum."""
    e = np.asarray(e, float)
    integral = np.asarray(integral, float)
    out = np.zeros_like(integral)
    pos = integral > 0
    if pos.sum() < 2:
        raise ValueError("need at least two positive integral values")
    le, li = np.log(e[pos]), np.log(integral[pos])
    slope = np.gradient(li, le)          # d ln I / d ln E (central differences)
    out[pos] = -slope * integral[pos] / e[pos]
    return np.clip(out, 0.0, None)


def cmd_spectrum(args):
    hdr, arr = _select(args.file, args.block)
    e = arr[:, args.energy_col] * args.energy_scale
    f = arr[:, args.flux_col] * args.scale

    keep = np.isfinite(e) & np.isfinite(f) & (e > 0) & (f >= 0)
    if args.emin is not None:
        keep &= e >= args.emin
    if args.emax is not None:
        keep &= e <= args.emax
    e, f = e[keep], f[keep]
    order = np.argsort(e)
    e, f = e[order], f[order]
    e, unique_idx = np.unique(e, return_index=True)
    f = f[unique_idx]

    if args.integral:
        f = integral_to_differential(e, f)

    # Trim zero tails (a spectrum that is zero at both ends of a segment adds nothing).
    nz = np.nonzero(f > 0)[0]
    if nz.size == 0:
        sys.exit("All spectrum values are zero after filtering.")
    lo, hi = max(nz[0] - 1, 0), min(nz[-1] + 1, len(f) - 1)
    e, f = e[lo:hi + 1], f[lo:hi + 1]

    spec = Spectrum(e, f, source=args.file)
    notes = [f"source file: {Path(args.file).name}, block {args.block}",
             f"energy column {args.energy_col} x {args.energy_scale}, value column {args.flux_col} x {args.scale}",
             "converted from integral to differential" if args.integral else "differential values as given",
             f"integral over table: {spec.integral:.6e} (flux: cm^-2 s^-1, fluence: cm^-2)"]
    write_two_column(args.out, e, f, notes)
    print(f"Wrote {args.out}: {len(e)} points, {e[0]:.3g}-{e[-1]:.3g} MeV, integral {spec.integral:.4e}")
    if args.check_integral_col is not None:
        given = arr[:, args.check_integral_col][keep][order][unique_idx][lo:hi + 1][0] * args.scale
        print(f"Check: integral flux from file at {e[0]:.3g} MeV = {given:.4e}; "
              f"from interpolated differential = {spec.integral:.4e} "
              f"({100 * (spec.integral / given - 1):+.1f} %)")


def cmd_reference(args):
    hdr, arr = _select(args.file, args.block)
    x = arr[:, args.x_col].astype(float)
    y = arr[:, args.y_col].astype(float)
    if args.x_unit == "g/cm2":
        x = x / AL_DENSITY_G_CM3 * 10.0       # g/cm2 of Al -> mm
    elif args.x_unit == "mils":
        x = x * 0.0254
    if args.y_unit == "krad":
        y = y * 1000.0
    elif args.y_unit == "Gy":
        y = y * 100.0
    order = np.argsort(x)
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, "w", encoding="utf-8") as fh:
        fh.write(f"# SHIELDOSE-2 reference from {Path(args.file).name}, block {args.block}\n")
        fh.write("thickness_mm,dose_rad\n")
        for xi, yi in zip(x[order], y[order]):
            fh.write(f"{xi:.6e},{yi:.6e}\n")
    print(f"Wrote {out}: {len(x)} points ({x.min():.3g}-{x.max():.3g} mm Al)")


# ----------------------------------------------------------------------------- CLI
def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)

    pl = sub.add_parser("list", help="show the numeric tables in a file")
    pl.add_argument("file")
    pl.set_defaults(func=cmd_list)

    ps = sub.add_parser("spectrum", help="extract a spectrum for /source/spectrum")
    ps.add_argument("file")
    ps.add_argument("--block", type=int, default=0)
    ps.add_argument("--energy-col", type=int, default=0)
    ps.add_argument("--flux-col", type=int, default=2,
                    help="column with the differential value (or integral, with --integral)")
    ps.add_argument("--integral", action="store_true", help="input column is an integral spectrum")
    ps.add_argument("--energy-scale", type=float, default=1.0, help="multiply energies (e.g. 1e-3 for keV->MeV)")
    ps.add_argument("--scale", type=float, default=1.0, help="multiply values (unit conversion)")
    ps.add_argument("--emin", type=float, default=None)
    ps.add_argument("--emax", type=float, default=None)
    ps.add_argument("--check-integral-col", type=int, default=None,
                    help="column with the file's integral flux, to cross-check the interpolation")
    ps.add_argument("--out", required=True)
    ps.set_defaults(func=cmd_spectrum)

    pr = sub.add_parser("reference", help="extract a SHIELDOSE-2 dose-depth table")
    pr.add_argument("file")
    pr.add_argument("--block", type=int, default=0)
    pr.add_argument("--x-col", type=int, default=0)
    pr.add_argument("--y-col", type=int, required=True)
    pr.add_argument("--x-unit", choices=["mm", "g/cm2", "mils"], default="mm")
    pr.add_argument("--y-unit", choices=["rad", "krad", "Gy"], default="rad")
    pr.add_argument("--out", required=True)
    pr.set_defaults(func=cmd_reference)

    args = p.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
