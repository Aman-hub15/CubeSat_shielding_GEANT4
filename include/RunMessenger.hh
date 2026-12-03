// RunMessenger.hh — /output/ UI commands (master thread only).
#ifndef RunMessenger_h
#define RunMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class RunAction;
class G4UIdirectory;
class G4UIcmdWithAString;

class RunMessenger : public G4UImessenger
{
  public:
    explicit RunMessenger(RunAction* runAction);
    ~RunMessenger() override;

    void SetNewValue(G4UIcommand* command, G4String value) override;

  private:
    RunAction* fRunAction;
    G4UIdirectory* fDir = nullptr;
    G4UIcmdWithAString* fFileCmd = nullptr;
    G4UIcmdWithAString* fLabelCmd = nullptr;
};

#endif
