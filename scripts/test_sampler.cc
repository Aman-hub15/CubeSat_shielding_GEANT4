// test_sampler.cc — standalone unit test of SpectrumSampler (no Geant4 needed).
//
// Build and run from the project folder:
//   g++ -std=c++17 -O2 -Iinclude scripts/test_sampler.cc src/SpectrumSampler.cc -o test_sampler
//   ./test_sampler
//
// Checks: (1) integral and mean energy of a pure power law against the analytic
// values, (2) a table with zero tails (linear segments), (3) file reading.
// With an argument, prints samples for given (r1, r2) pairs for cross-checks.
#include "SpectrumSampler.hh"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <random>
#include <vector>

static int failures = 0;

static void check(bool ok, const char* what, double got, double want)
{
  std::printf("%-55s got %-14.6g want %-14.6g %s\n", what, got, want, ok ? "OK" : "FAIL");
  if (!ok) ++failures;
}

int main(int argc, char** argv)
{
  // ---- Cross-check mode: ./test_sampler <spectrum file> <file of "r1 r2" pairs>
  //      prints one sampled energy [MeV] per pair (compared with spectrum_tools.py).
  if (argc == 3) {
    SpectrumSampler s(argv[1]);
    std::ifstream in(argv[2]);
    double r1, r2;
    while (in >> r1 >> r2) std::printf("%.12e\n", s.SampleMeV(r1, r2));
    return 0;
  }

  // ---- 1. Power law f = E^-2 on [1, 100] MeV, sampled through a 7-point table
  std::vector<double> e, f;
  for (int i = 0; i <= 6; ++i) {
    const double ei = std::pow(10., i / 3.);   // 1 ... 100
    e.push_back(ei);
    f.push_back(1. / (ei * ei));
  }
  SpectrumSampler pl(e, f);
  const double wantI = 1. - 1. / 100.;
  check(std::fabs(pl.GetIntegral() / wantI - 1.) < 1e-12, "power law: integral", pl.GetIntegral(), wantI);

  std::mt19937_64 rng(42);
  std::uniform_real_distribution<double> uni(0., 1.);
  const int n = 2000000;
  double sum = 0., sumLog = 0.;
  int above10 = 0;
  for (int k = 0; k < n; ++k) {
    const double x = pl.SampleMeV(uni(rng), uni(rng));
    sum += x;
    sumLog += std::log(x);
    if (x > 10.) ++above10;
  }
  const double wantMean = std::log(100.) / wantI;               // <E> for E^-2
  const double wantFrac = (1. / 10. - 1. / 100.) / wantI;       // P(E > 10 MeV)
  check(std::fabs(sum / n / wantMean - 1.) < 5e-3, "power law: mean energy [MeV]", sum / n, wantMean);
  check(std::fabs(double(above10) / n / wantFrac - 1.) < 1e-2, "power law: fraction above 10 MeV",
        double(above10) / n, wantFrac);

  // ---- 2. Table with zero tails: f = 0, 2, 2, 0 at E = 1, 2, 3, 4 (trapezoid)
  SpectrumSampler tz({1., 2., 3., 4.}, {0., 2., 2., 0.});
  check(std::fabs(tz.GetIntegral() - 4.) < 1e-12, "zero tails: integral", tz.GetIntegral(), 4.);
  double m = 0.;
  for (int k = 0; k < n; ++k) m += tz.SampleMeV(uni(rng), uni(rng));
  check(std::fabs(m / n / 2.5 - 1.) < 2e-3, "zero tails: mean energy (symmetric -> 2.5)", m / n, 2.5);

  // ---- 3. File reading with header, comment and comma separators
  {
    std::ofstream out("test_spectrum.csv");
    out << "# comment line\nenergy_MeV,differential_value\n1.0,1.0\n10.0,0.01\n100.0,1e-4\n";
  }
  SpectrumSampler fs("test_spectrum.csv");
  check(fs.GetNumberOfPoints() == 3, "file: points read", fs.GetNumberOfPoints(), 3);
  check(std::fabs(fs.GetIntegral() / wantI - 1.) < 1e-12, "file: integral (E^-2)", fs.GetIntegral(), wantI);

  std::printf("\n%s (%d failure%s)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED", failures,
              failures == 1 ? "" : "s");
  return failures;
}
