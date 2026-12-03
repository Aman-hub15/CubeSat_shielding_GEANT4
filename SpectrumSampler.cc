// SpectrumSampler.cc — see header for the method.
#include "SpectrumSampler.hh"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
constexpr double kGammaTolerance = 1.0e-9;   // |gamma + 1| below this -> 1/E segment
}

SpectrumSampler::SpectrumSampler(const std::string& path) : fSource(path)
{
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("SpectrumSampler: cannot open spectrum file '" + path + "'");
  }

  std::string line;
  while (std::getline(in, line)) {
    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos || line[first] == '#') continue;
    for (char& c : line) {
      if (c == ',' || c == ';' || c == '\t' || c == '\r') c = ' ';
    }
    std::istringstream ss(line);
    double e = 0., f = 0.;
    if (!(ss >> e >> f)) continue;   // header or text line
    fE.push_back(e);
    fF.push_back(f);
  }

  Validate();
  Build();
}

SpectrumSampler::SpectrumSampler(const std::vector<double>& energyMeV,
                                 const std::vector<double>& value)
  : fE(energyMeV), fF(value), fSource("<arrays>")
{
  Validate();
  Build();
}

void SpectrumSampler::Validate() const
{
  if (fE.size() != fF.size()) {
    throw std::runtime_error("SpectrumSampler: energy and value arrays differ in length");
  }
  if (fE.size() < 2) {
    throw std::runtime_error("SpectrumSampler: need at least two spectrum points in '" + fSource + "'");
  }
  for (std::size_t i = 0; i < fE.size(); ++i) {
    if (!(fE[i] > 0.) || !std::isfinite(fE[i])) {
      throw std::runtime_error("SpectrumSampler: energies must be positive and finite");
    }
    if (!(fF[i] >= 0.) || !std::isfinite(fF[i])) {
      throw std::runtime_error("SpectrumSampler: spectrum values must be >= 0 and finite");
    }
    if (i > 0 && !(fE[i] > fE[i - 1])) {
      throw std::runtime_error("SpectrumSampler: energies must be strictly increasing");
    }
  }
}

double SpectrumSampler::SegmentIntegral(std::size_t i) const
{
  const double e1 = fE[i], e2 = fE[i + 1];
  const double f1 = fF[i], f2 = fF[i + 1];
  if (!fPowerLaw[i]) {
    return 0.5 * (f1 + f2) * (e2 - e1);
  }
  const double g = fGamma[i];
  if (std::fabs(g + 1.) < kGammaTolerance) {
    return f1 * e1 * std::log(e2 / e1);
  }
  return f1 * e1 / (g + 1.) * (std::pow(e2 / e1, g + 1.) - 1.);
}

void SpectrumSampler::Build()
{
  const std::size_t nSeg = fE.size() - 1;
  fGamma.assign(nSeg, 0.);
  fPowerLaw.assign(nSeg, false);
  fCdf.assign(nSeg, 0.);

  double running = 0.;
  for (std::size_t i = 0; i < nSeg; ++i) {
    if (fF[i] > 0. && fF[i + 1] > 0.) {
      fPowerLaw[i] = true;
      fGamma[i] = std::log(fF[i + 1] / fF[i]) / std::log(fE[i + 1] / fE[i]);
    }
    running += SegmentIntegral(i);
    fCdf[i] = running;
  }
  fTotal = running;
  if (!(fTotal > 0.)) {
    throw std::runtime_error("SpectrumSampler: spectrum integral is zero in '" + fSource + "'");
  }
}

double SpectrumSampler::SampleInSegment(std::size_t i, double u) const
{
  const double e1 = fE[i], e2 = fE[i + 1];
  const double f1 = fF[i], f2 = fF[i + 1];

  if (!fPowerLaw[i]) {
    // Linear f(E) = f1 + s (E - e1); solve f1 x + s x^2 / 2 = u * I for x.
    const double s = (f2 - f1) / (e2 - e1);
    const double target = u * SegmentIntegral(i);
    double x;
    if (std::fabs(s) < 1.0e-300) {
      x = target / f1;
    } else {
      x = (-f1 + std::sqrt(std::max(0., f1 * f1 + 2. * s * target))) / s;
    }
    return std::clamp(e1 + x, e1, e2);
  }

  const double g = fGamma[i];
  double e;
  if (std::fabs(g + 1.) < kGammaTolerance) {
    e = e1 * std::pow(e2 / e1, u);
  } else {
    const double a = std::pow(e2 / e1, g + 1.) - 1.;
    e = e1 * std::pow(1. + u * a, 1. / (g + 1.));
  }
  return std::clamp(e, e1, e2);
}

double SpectrumSampler::SampleMeV(double r1, double r2) const
{
  const double target = r1 * fTotal;
  auto it = std::upper_bound(fCdf.begin(), fCdf.end(), target);
  std::size_t i = static_cast<std::size_t>(std::distance(fCdf.begin(), it));
  if (i >= fCdf.size()) i = fCdf.size() - 1;

  // Skip empty segments (zero-zero) that upper_bound can land on at edges.
  while (i < fCdf.size() - 1 && SegmentIntegral(i) <= 0.) ++i;

  return SampleInSegment(i, r2);
}
