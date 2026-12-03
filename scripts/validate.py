#!/usr/bin/env python3
"""
validate.py
-----------
Checks the dose normalisation with macros/validation.mac (100 MeV protons on an
unshielded silicon sphere).

For a thin target crossed in straight lines, dose per unit fluence equals the
mass stopping power:
    S/rho [MeV cm^2/g] = D_per_primary [Gy] * 6.2415e9 [MeV/g per Gy] * pi R^2 [cm^2]

Compare the printed value with NIST PSTAR (silicon, 100 MeV, electronic stopping
power): https://physics.nist.gov/PhysRefData/Star/Text/PSTAR.html

Usage
    python scripts/validate.py build/validation_results.csv --pstar <PSTAR value>
"""
import argparse
import csv
import math

MEV_PER_G_PER_GY = 6.241509e9    # 1 Gy = 1 J/kg = 6.241509e12 MeV/kg


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("csv")
    ap.add_argument("--label", default="validation_p100MeV")
    ap.add_argument("--pstar", type=float, default=None,
                    help="NIST PSTAR electronic stopping power of Si at the test energy [MeV cm2/g]")
    args = ap.parse_args()

    row = None
    with open(args.csv, newline="", encoding="utf-8") as fh:
        for r in csv.DictReader(fh):
            if r["label"] == args.label:
                row = r
    if row is None:
        raise SystemExit(f"No row with label '{args.label}' in {args.csv}")

    d_pp = float(row["dose_per_primary_Gy"])
    rel = float(row["dose_rel_error"])
    r_cm = float(row["source_radius_cm"])
    s_rho = d_pp * MEV_PER_G_PER_GY * math.pi * r_cm ** 2

    print(f"Primaries               : {row['n_primaries']} ({row['n_hit_events']} hit the target)")
    print(f"Expected hit fraction   : {(float(row['target_radius_mm']) / (10 * r_cm)) ** 2:.4f}  "
          f"(measured {int(row['n_hit_events']) / int(row['n_primaries']):.4f})")
    print(f"Dose per primary        : {d_pp:.4e} Gy  (± {100 * rel:.2f} %)")
    print(f"Geant4 mass stopping pwr: {s_rho:.3f} ± {s_rho * rel:.3f} MeV cm2/g")
    if args.pstar:
        print(f"NIST PSTAR              : {args.pstar:.3f} MeV cm2/g")
        print(f"Ratio Geant4 / PSTAR    : {s_rho / args.pstar:.4f}")


if __name__ == "__main__":
    main()
