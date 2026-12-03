// PrimaryGeneratorAction.hh
// -----------------------------------------------------------------------------
// Isotropic radiation field around the shield.
//
// Primaries start at a uniformly random point on a sphere of radius R just
// outside the shield and travel inward with a cosine-law angular distribution
// about the inward normal. This is exactly the set of particles that cross
// the sphere in an isotropic field, so inside the sphere the flux is
// isotropic and N primaries correspond to an omnidirectional fluence of
//
//        Phi = N / (pi R^2)            [particles / cm^2]
//
// (used in scripts/analyze_dose.py to convert dose per primary to dose rate).
//
// Energy: sampled from a tabulated spectrum (/source/spectrum <file>), or a
// single energy (/source/monoEnergy) when no spectrum is loaded.
// -----------------------------------------------------------------------------
#ifndef PrimaryGeneratorAction_h
#define PrimaryGeneratorAction_h 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "globals.hh"

#include <memory>

class DetectorConstruction;
class G4Event;
class G4ParticleGun;
class SourceMessenger;
class SpectrumSampler;

class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
  public:
    explicit PrimaryGeneratorAction(const DetectorConstruction* detector);
    ~PrimaryGeneratorAction() override;

    void GeneratePrimaries(G4Event* event) override;

    void SetParticle(const G4String& name);
    void SetSpectrumFile(const G4String& path);   // "none" -> mono-energetic
    void SetMonoEnergy(G4double energy);

  private:
    const DetectorConstruction* fDetector;
    G4ParticleGun* fGun = nullptr;
    std::unique_ptr<SpectrumSampler> fSampler;
    G4double fMonoEnergy;
    SourceMessenger* fMessenger = nullptr;
};

#endif
