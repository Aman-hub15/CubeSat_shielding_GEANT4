// EventAction.hh — sums the energy deposited in the target during one event.
#ifndef EventAction_h
#define EventAction_h 1

#include "G4UserEventAction.hh"
#include "globals.hh"

class RunAction;

class EventAction : public G4UserEventAction
{
  public:
    explicit EventAction(RunAction* runAction) : fRunAction(runAction) {}
    ~EventAction() override = default;

    void BeginOfEventAction(const G4Event* event) override;
    void EndOfEventAction(const G4Event* event) override;

    void AddEdep(G4double edep, G4bool fromPrimary)
    {
      fEdep += edep;
      if (fromPrimary) fEdepPrimary += edep;
    }

  private:
    RunAction* fRunAction;
    G4double fEdep = 0.;
    G4double fEdepPrimary = 0.;
};

#endif
