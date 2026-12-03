// SpectrumSampler.hh
// -----------------------------------------------------------------------------
// Samples particle energies from a tabulated differential spectrum
// (energy [MeV], differential flux or fluence [per MeV]).
//
// Between two table points the spectrum is treated as a power law
// (straight line in log-log space), which is how radiation-environment
// spectra (AP-8/AE-8, AP-9/AE-9, solar-proton models) are normally
// interpolated. If one of the two points is zero, that segment is treated
// as linear. Sampling is exact inverse-CDF sampling, segment by segment.
//
// This class is deliberately free of Geant4 headers so it can be compiled
// and unit-tested on its own (see scripts/test_sampler.cc).
// -----------------------------------------------------------------------------
#ifndef SpectrumSampler_h
#define SpectrumSampler_h 1

#include <string>
#include <vector>

class SpectrumSampler
{
  public:
    // Reads a two-column text file: energy [MeV], differential value [1/MeV].
    // Separators may be commas, semicolons, tabs or spaces. Lines that do not
    // start with two numbers (headers, '#' comments) are skipped.
    // Throws std::runtime_error on an unreadable or invalid table.
    explicit SpectrumSampler(const std::string& path);

    // Builds a sampler directly from arrays (used by the unit test).
    SpectrumSampler(const std::vector<double>& energyMeV,
                    const std::vector<double>& value);

    // Samples one energy [MeV] from two independent uniform numbers in [0,1).
    double SampleMeV(double r1, double r2) const;

    // Integral of the table over [Emin, Emax] with the same interpolation
    // used for sampling: the total flux [cm^-2 s^-1] or fluence [cm^-2].
    double GetIntegral() const { return fTotal; }

    double GetEminMeV() const { return fE.front(); }
    double GetEmaxMeV() const { return fE.back(); }
    std::size_t GetNumberOfPoints() const { return fE.size(); }
    const std::string& GetSource() const { return fSource; }

  private:
    void Validate() const;
    void Build();
    double SegmentIntegral(std::size_t i) const;
    double SampleInSegment(std::size_t i, double u) const;

    std::vector<double> fE;       // energies [MeV], strictly increasing
    std::vector<double> fF;       // differential values (>= 0)
    std::vector<double> fGamma;   // log-log slope of each segment
    std::vector<bool>   fPowerLaw;// true: power-law segment, false: linear
    std::vector<double> fCdf;     // cumulative integral at segment ends
    double fTotal = 0.;
    std::string fSource;
};

#endif
