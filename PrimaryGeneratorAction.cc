// PrimaryGeneratorAction.cc
#include "PrimaryGeneratorAction.hh"

#include "DetectorConstruction.hh"
#include "SourceMessenger.hh"
#include "SpectrumSampler.hh"

#include "G4Event.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "G4Threading.hh"
#include "Randomize.hh"

#include <algorithm>
#include <cmath>
#include <stdexcept>

PrimaryGeneratorAction::PrimaryGeneratorAction(const DetectorConstruction* detector)
  : fDetector(detector), fMonoEnergy(100. * MeV)
{
  fGun = new G4ParticleGun(1);
  SetParticle("proton");
  fGun->SetParticleEnergy(fMonoEnergy);
  fMessenger = new SourceMessenger(this);
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fMessenger;
  delete fGun;
}

void PrimaryGeneratorAction::SetParticle(const G4String& name)
{
  G4ParticleDefinition* particle = G4ParticleTable::GetParticleTable()->FindParticle(name);
  if (particle == nullptr) {
    G4Exception("PrimaryGeneratorAction::SetParticle()", "Source001", JustWarning,
                ("Unknown particle '" + name + "', particle unchanged.").c_str());
    return;
  }
  fGun->SetParticleDefinition(particle);
}

void PrimaryGeneratorAction::SetSpectrumFile(const G4String& path)
{
  if (path == "none" || path.empty()) {
    fSampler.reset();
    return;
  }
  try {
    auto sampler = std::make_unique<SpectrumSampler>(path);
    if (G4Threading::G4GetThreadId() <= 0) {   // print once (master/sequential or worker 0)
      G4cout << "Spectrum loaded: " << path << "\n"
             << "  points: " << sampler->GetNumberOfPoints()
             << ", range: " << sampler->GetEminMeV() << " - " << sampler->GetEmaxMeV() << " MeV"
             << ", integral: " << sampler->GetIntegral() << " (file units x MeV)" << G4endl;
    }
    fSampler = std::move(sampler);
  } catch (const std::exception& e) {
    G4Exception("PrimaryGeneratorAction::SetSpectrumFile()", "Source002", FatalException, e.what());
  }
}

void PrimaryGeneratorAction::SetMonoEnergy(G4double energy)
{
  fMonoEnergy = energy;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event)
{
  const G4double radius = fDetector->GetSourceRadius();

  // Uniform point on the source sphere; n is the outward normal there.
  const G4double cosT = 2. * G4UniformRand() - 1.;
  const G4double sinT = std::sqrt(std::max(0., 1. - cosT * cosT));
  const G4double phi = twopi * G4UniformRand();
  const G4ThreeVector n(sinT * std::cos(phi), sinT * std::sin(phi), cosT);

  // Cosine-law direction about the inward normal (-n): cos(alpha) = sqrt(u).
  const G4double cosA = std::sqrt(G4UniformRand());
  const G4double sinA = std::sqrt(std::max(0., 1. - cosA * cosA));
  const G4double psi = twopi * G4UniformRand();
  const G4ThreeVector u = n.orthogonal().unit();
  const G4ThreeVector v = n.cross(u);
  const G4ThreeVector dir = -cosA * n + sinA * (std::cos(psi) * u + std::sin(psi) * v);

  G4double energy = fMonoEnergy;
  if (fSampler) {
    const G4double r1 = G4UniformRand();
    const G4double r2 = G4UniformRand();
    energy = fSampler->SampleMeV(r1, r2) * MeV;
  }

  fGun->SetParticlePosition(radius * n);
  fGun->SetParticleMomentumDirection(dir.unit());
  fGun->SetParticleEnergy(energy);
  fGun->GeneratePrimaryVertex(event);
}
