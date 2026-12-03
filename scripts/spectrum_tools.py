"""
spectrum_tools.py
-----------------
Reading, integrating and sampling tabulated differential spectra.

This mirrors src/SpectrumSampler.cc exactly (power-law interpolation between
points, linear where a point is zero), so the integral flux used to normalise
the Geant4 dose in analyze_dose.py is the same quantity the simulation sampled.
"""
from __future__ import annotations

import re
from dataclasses import dataclass
from pathlib import Path

import numpy as np

_GAMMA_TOL = 1.0e-9
_SPLIT = re.compile(r"[,\s;]+")


@dataclass
class Spectrum:
    energy_mev: np.ndarray      # strictly increasing, > 0
    value: np.ndarray           # differential flux [cm^-2 s^-1 MeV^-1] or fluence [cm^-2 MeV^-1]
    source: str = "<arrays>"

    def __post_init__(self):
        self.energy_mev = np.asarray(self.energy_mev, dtype=float)
        self.value = np.asarray(self.value, dtype=float)
        _validate(self.energy_mev, self.value, self.source)
        self._build()

    # ------------------------------------------------------------------ build
    def _build(self):
        e, f = self.energy_mev, self.value
        e1, e2, f1, f2 = e[:-1], e[1:], f[:-1], f[1:]
        self.power_law = (f1 > 0) & (f2 > 0)
        with np.errstate(divide="ignore", invalid="ignore"):
            self.gamma = np.where(self.power_law, np.log(f2 / f1) / np.log(e2 / e1), 0.0)
        self.seg_integral = np.array([self._segment_integral(i) for i in range(len(e1))])
        self.cdf = np.cumsum(self.seg_integral)
        self.total = float(self.cdf[-1])
        if not self.total > 0:
            raise ValueError(f"spectrum integral is zero in '{self.source}'")

    def _segment_integral(self, i: int) -> float:
        e1, e2 = self.energy_mev[i], self.energy_mev[i + 1]
        f1, f2 = self.value[i], self.value[i + 1]
        if not self.power_law[i]:
            return 0.5 * (f1 + f2) * (e2 - e1)
        g = self.gamma[i]
        if abs(g + 1.0) < _GAMMA_TOL:
            return f1 * e1 * np.log(e2 / e1)
        return f1 * e1 / (g + 1.0) * ((e2 / e1) ** (g + 1.0) - 1.0)

    # ------------------------------------------------------------------ public
    @property
    def integral(self) -> float:
        """Integral over the table: total flux [cm^-2 s^-1] or fluence [cm^-2]."""
        return self.total

    def integral_above(self, e_mev: float) -> float:
        """Integral from e_mev to the top of the table (same interpolation)."""
        e = self.energy_mev
        if e_mev <= e[0]:
            return self.total
        if e_mev >= e[-1]:
            return 0.0
        i = int(np.searchsorted(e, e_mev, side="right") - 1)
        # Integral of segment i from e[i] to e_mev
        part = Spectrum._partial(e[i], e_mev, self.value[i], self.gamma[i], self.power_law[i],
                                 (self.value[i + 1] - self.value[i]) / (e[i + 1] - e[i]))
        below = (self.cdf[i - 1] if i > 0 else 0.0) + part
        return self.total - below

    @staticmethod
    def _partial(e1, e, f1, g, power, slope):
        if not power:
            x = e - e1
            return f1 * x + 0.5 * slope * x * x
        if abs(g + 1.0) < _GAMMA_TOL:
            return f1 * e1 * np.log(e / e1)
        return f1 * e1 / (g + 1.0) * ((e / e1) ** (g + 1.0) - 1.0)

    def sample(self, n: int, rng: np.random.Generator | None = None) -> np.ndarray:
        """Draw n energies [MeV] with the same algorithm as the C++ sampler."""
        rng = rng or np.random.default_rng()
        r1, r2 = rng.random(n), rng.random(n)
        return np.array([self.sample_one(a, b) for a, b in zip(r1, r2)])

    def sample_one(self, r1: float, r2: float) -> float:
        i = int(np.searchsorted(self.cdf, r1 * self.total, side="right"))
        i = min(i, len(self.cdf) - 1)
        while i < len(self.cdf) - 1 and self.seg_integral[i] <= 0:
            i += 1
        return self._sample_in_segment(i, r2)

    def _sample_in_segment(self, i: int, u: float) -> float:
        e1, e2 = self.energy_mev[i], self.energy_mev[i + 1]
        f1, f2 = self.value[i], self.value[i + 1]
        if not self.power_law[i]:
            s = (f2 - f1) / (e2 - e1)
            target = u * self.seg_integral[i]
            if abs(s) < 1e-300:
                x = target / f1
            else:
                x = (-f1 + np.sqrt(max(0.0, f1 * f1 + 2.0 * s * target))) / s
            return float(np.clip(e1 + x, e1, e2))
        g = self.gamma[i]
        if abs(g + 1.0) < _GAMMA_TOL:
            e = e1 * (e2 / e1) ** u
        else:
            a = (e2 / e1) ** (g + 1.0) - 1.0
            e = e1 * (1.0 + u * a) ** (1.0 / (g + 1.0))
        return float(np.clip(e, e1, e2))

    def pdf(self, e_mev: np.ndarray) -> np.ndarray:
        """Interpolated differential value at arbitrary energies (for checks/plots)."""
        e_mev = np.asarray(e_mev, dtype=float)
        out = np.zeros_like(e_mev)
        idx = np.clip(np.searchsorted(self.energy_mev, e_mev, side="right") - 1, 0, len(self.gamma) - 1)
        inside = (e_mev >= self.energy_mev[0]) & (e_mev <= self.energy_mev[-1])
        for k in np.nonzero(inside)[0]:
            i = idx[k]
            e1, f1 = self.energy_mev[i], self.value[i]
            if self.power_law[i]:
                out[k] = f1 * (e_mev[k] / e1) ** self.gamma[i]
            else:
                s = (self.value[i + 1] - f1) / (self.energy_mev[i + 1] - e1)
                out[k] = f1 + s * (e_mev[k] - e1)
        return out


def _validate(e: np.ndarray, f: np.ndarray, source: str):
    if e.shape != f.shape:
        raise ValueError(f"energy and value arrays differ in length in '{source}'")
    if e.size < 2:
        raise ValueError(f"need at least two spectrum points in '{source}'")
    if not np.all(np.isfinite(e)) or np.any(e <= 0):
        raise ValueError(f"energies must be positive and finite in '{source}'")
    if not np.all(np.isfinite(f)) or np.any(f < 0):
        raise ValueError(f"spectrum values must be >= 0 and finite in '{source}'")
    if np.any(np.diff(e) <= 0):
        raise ValueError(f"energies must be strictly increasing in '{source}'")


def read_two_column(path: str | Path) -> Spectrum:
    """Read a spectrum file with the same rules as the C++ reader."""
    energies, values = [], []
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            stripped = line.strip()
            if not stripped or stripped.startswith("#"):
                continue
            tokens = [t for t in _SPLIT.split(stripped) if t]
            if len(tokens) < 2:
                continue
            try:
                e, f = float(tokens[0]), float(tokens[1])
            except ValueError:
                continue
            energies.append(e)
            values.append(f)
    return Spectrum(np.array(energies), np.array(values), source=str(path))


def write_two_column(path: str | Path, energy_mev, value, header_lines=()):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        for h in header_lines:
            fh.write(f"# {h}\n")
        fh.write("energy_MeV,differential_value\n")
        for e, f in zip(energy_mev, value):
            fh.write(f"{e:.6e},{f:.6e}\n")
