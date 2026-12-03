// DetectorMessenger.hh — /shield/ UI commands for DetectorConstruction.
#ifndef DetectorMessenger_h
#define DetectorMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class DetectorConstruction;
class G4UIdirectory;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithAString;
class G4UIcmdWithoutParameter;

class DetectorMessenger : public G4UImessenger
{
  public:
    explicit DetectorMessenger(DetectorConstruction* detector);
    ~DetectorMessenger() override;

    void SetNewValue(G4UIcommand* command, G4String value) override;

  private:
    DetectorConstruction* fDetector;

    G4UIdirectory* fDir = nullptr;
    G4UIcmdWithADoubleAndUnit* fThicknessCmd = nullptr;
    G4UIcmdWithAString* fMaterialCmd = nullptr;
    G4UIcmdWithAString* fTargetMaterialCmd = nullptr;
    G4UIcmdWithADoubleAndUnit* fTargetRadiusCmd = nullptr;
    G4UIcmdWithADoubleAndUnit* fCavityRadiusCmd = nullptr;
    G4UIcmdWithoutParameter* fPrintCmd = nullptr;
};

#endif
