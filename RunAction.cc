// RunAction.cc
#include "RunAction.hh"

#include "DetectorConstruction.hh"
#include "RunMessenger.hh"

#include "G4AccumulableManager.hh"
#include "G4Run.hh"
#include "G4SystemOfUnits.hh"
#include "G4Threading.hh"
#include "G4UnitsTable.hh"
#include "G4Version.hh"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>

RunAction::RunAction(const DetectorConstruction* detector) : fDetector(detector)
{
  auto* manager = G4AccumulableManager::Instance();
#if G4VERSION_NUMBER >= 1130
  manager->Register(fEdep);
  manager->Register(fEdep2);
  manager->Register(fEdepPrimary);
  manager->Register(fHitEvents);
#else
  manager->RegisterAccumulable(fEdep);
  manager->RegisterAccumulable(fEdep2);
  manager->RegisterAccumulable(fEdepPrimary);
  manager->RegisterAccumulable(fHitEvents);
#endif

  // Output settings only matter on the master (where the CSV is written).
  if (G4Threading::IsMasterThread()) {
    fMessenger = new RunMessenger(this);
  }
}

RunAction::~RunAction()
{
  delete fMessenger;
}

void RunAction::BeginOfRunAction(const G4Run*)
{
  G4AccumulableManager::Instance()->Reset();
}

void RunAction::AddEvent(G4double edep, G4double edepPrimary)
{
  if (edep <= 0.) return;
  fEdep += edep;
  fEdep2 += edep * edep;
  fEdepPrimary += edepPrimary;
  fHitEvents += 1;
}

void RunAction::EndOfRunAction(const G4Run* run)
{
  G4AccumulableManager::Instance()->Merge();
  if (!IsMaster()) return;

  const G4int nEvents = run->GetNumberOfEvent();
  if (nEvents == 0) return;

  const G4double edep = fEdep.GetValue();
  const G4double edep2 = fEdep2.GetValue();
  const G4double edepPrim = fEdepPrimary.GetValue();
  const G4int nHit = fHitEvents.GetValue();

  const G4double n = static_cast<G4double>(nEvents);
  const G4double mean = edep / n;                       // per primary
  const G4double meanSq = edep2 / n;
  const G4double variance = (n > 1.) ? std::max(0., meanSq - mean * mean) / (n - 1.) : 0.;
  const G4double relError = (mean > 0.) ? std::sqrt(variance) / mean : 0.;

  const G4double mass = fDetector->GetTargetMass();
  const G4double dosePerPrimary = mean / mass;          // internal units

  G4cout << "\n================ Run summary: " << fLabel << " ================\n"
         << " Shield          : " << fDetector->GetShieldMaterialName() << ", "
         << G4BestUnit(fDetector->GetShieldThickness(), "Length") << "\n"
         << " Primaries       : " << nEvents << " (" << nHit << " deposited energy in the target)\n"
         << " Total Edep      : " << G4BestUnit(edep, "Energy") << "\n"
         << " Dose / primary  : " << dosePerPrimary / gray << " Gy  (rel. error "
         << 100. * relError << " %)\n"
         << "==========================================================\n"
         << G4endl;

  if (nHit < 100) {
    G4cout << "WARNING: fewer than 100 events deposited energy; increase the number of primaries."
           << G4endl;
  }

  WriteCsvLine(nEvents, edep, edep2, edepPrim, nHit, dosePerPrimary / gray, relError);
}

void RunAction::WriteCsvLine(G4int nEvents, G4double edep, G4double edep2, G4double edepPrim,
                             G4int nHit, G4double dosePerPrimaryGy, G4double relError) const
{
  G4bool writeHeader = true;
  {
    std::ifstream check(fOutputFile);
    writeHeader = !check.good() || check.peek() == std::ifstream::traits_type::eof();
  }

  std::ofstream out(fOutputFile, std::ios::app);
  if (!out) {
    G4Exception("RunAction::WriteCsvLine()", "Run001", JustWarning,
                ("Cannot open output file " + fOutputFile).c_str());
    return;
  }

  if (writeHeader) {
    out << "label,shield_material,shield_thickness_mm,shield_areal_density_g_cm2,"
           "target_material,target_radius_mm,target_mass_kg,source_radius_cm,"
           "n_primaries,n_hit_events,edep_total_MeV,edep2_total_MeV2,edep_primary_MeV,"
           "dose_per_primary_Gy,dose_rel_error\n";
  }

  out << std::setprecision(10) << fLabel << ','
      << fDetector->GetShieldMaterialName() << ','
      << fDetector->GetShieldThickness() / mm << ','
      << fDetector->GetShieldArealDensity() / (g / cm2) << ','
      << fDetector->GetTargetMaterialName() << ','
      << fDetector->GetTargetRadius() / mm << ','
      << fDetector->GetTargetMass() / kg << ','
      << fDetector->GetSourceRadius() / cm << ','
      << nEvents << ','
      << nHit << ','
      << edep / MeV << ','
      << edep2 / (MeV * MeV) << ','
      << edepPrim / MeV << ','
      << dosePerPrimaryGy << ','
      << relError << '\n';

  G4cout << "Result appended to " << fOutputFile << G4endl;
}
