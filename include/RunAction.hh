// RunAction.hh
// -----------------------------------------------------------------------------
// Accumulates the energy deposited in the silicon target over a run
// (thread-safe with G4Accumulable) and, on the master, appends one line per
// run to a CSV file:
//
//   label, shield material, thickness [mm], areal density [g/cm2],
//   target material, target radius [mm], target mass [kg], source radius [cm],
//   N primaries, events with a deposit, sum Edep [MeV], sum Edep^2 [MeV^2],
//   Edep from primaries [MeV], dose per primary [Gy], relative error
//
// Dose per primary = (sum Edep / N) / target mass. Its statistical error is
// the standard error of the per-event mean, computed from sum Edep^2.
// -----------------------------------------------------------------------------
#ifndef RunAction_h
#define RunAction_h 1

#include "G4Accumulable.hh"
#include "G4UserRunAction.hh"
#include "globals.hh"

class DetectorConstruction;
class G4Run;
class RunMessenger;

class RunAction : public G4UserRunAction
{
  public:
    explicit RunAction(const DetectorConstruction* detector);
    ~RunAction() override;

    void BeginOfRunAction(const G4Run* run) override;
    void EndOfRunAction(const G4Run* run) override;

    void AddEvent(G4double edep, G4double edepPrimary);

    void SetOutputFile(const G4String& file) { fOutputFile = file; }
    void SetLabel(const G4String& label) { fLabel = label; }

  private:
    void WriteCsvLine(G4int nEvents, G4double edep, G4double edep2, G4double edepPrim,
                      G4int nHit, G4double dosePerPrimary, G4double relError) const;

    const DetectorConstruction* fDetector;

    G4Accumulable<G4double> fEdep = 0.;
    G4Accumulable<G4double> fEdep2 = 0.;
    G4Accumulable<G4double> fEdepPrimary = 0.;
    G4Accumulable<G4int> fHitEvents = 0;

    G4String fOutputFile = "dose_results.csv";
    G4String fLabel = "run";
    RunMessenger* fMessenger = nullptr;
};

#endif
