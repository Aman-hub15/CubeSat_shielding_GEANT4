// SourceMessenger.hh — /source/ UI commands for PrimaryGeneratorAction.
#ifndef SourceMessenger_h
#define SourceMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class PrimaryGeneratorAction;
class G4UIdirectory;
class G4UIcmdWithAString;
class G4UIcmdWithADoubleAndUnit;

class SourceMessenger : public G4UImessenger
{
  public:
    explicit SourceMessenger(PrimaryGeneratorAction* generator);
    ~SourceMessenger() override;

    void SetNewValue(G4UIcommand* command, G4String value) override;

  private:
    PrimaryGeneratorAction* fGenerator;

    G4UIdirectory* fDir = nullptr;
    G4UIcmdWithAString* fParticleCmd = nullptr;
    G4UIcmdWithAString* fSpectrumCmd = nullptr;
    G4UIcmdWithADoubleAndUnit* fMonoEnergyCmd = nullptr;
};

#endif
