// DetectorMessenger.cc
#include "DetectorMessenger.hh"

#include "DetectorConstruction.hh"

#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIdirectory.hh"

DetectorMessenger::DetectorMessenger(DetectorConstruction* detector) : fDetector(detector)
{
  fDir = new G4UIdirectory("/shield/");
  fDir->SetGuidance("Spherical shielding geometry (shield shell + silicon target).");

  fThicknessCmd = new G4UIcmdWithADoubleAndUnit("/shield/thickness", this);
  fThicknessCmd->SetGuidance("Shield shell thickness (0 = unshielded).");
  fThicknessCmd->SetParameterName("thickness", false);
  fThicknessCmd->SetRange("thickness>=0.");
  fThicknessCmd->SetUnitCategory("Length");
  fThicknessCmd->SetDefaultUnit("mm");
  fThicknessCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fThicknessCmd->SetToBeBroadcasted(false);

  fMaterialCmd = new G4UIcmdWithAString("/shield/material", this);
  fMaterialCmd->SetGuidance("Shield material (NIST name, e.g. G4_Al, G4_Ta, G4_W, G4_POLYETHYLENE).");
  fMaterialCmd->SetParameterName("material", false);
  fMaterialCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fMaterialCmd->SetToBeBroadcasted(false);

  fTargetMaterialCmd = new G4UIcmdWithAString("/shield/targetMaterial", this);
  fTargetMaterialCmd->SetGuidance("Dose target material (NIST name, default G4_Si).");
  fTargetMaterialCmd->SetParameterName("material", false);
  fTargetMaterialCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fTargetMaterialCmd->SetToBeBroadcasted(false);

  fTargetRadiusCmd = new G4UIcmdWithADoubleAndUnit("/shield/targetRadius", this);
  fTargetRadiusCmd->SetGuidance("Radius of the spherical dose target (must be < cavity radius).");
  fTargetRadiusCmd->SetParameterName("radius", false);
  fTargetRadiusCmd->SetRange("radius>0.");
  fTargetRadiusCmd->SetUnitCategory("Length");
  fTargetRadiusCmd->SetDefaultUnit("mm");
  fTargetRadiusCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fTargetRadiusCmd->SetToBeBroadcasted(false);

  fCavityRadiusCmd = new G4UIcmdWithADoubleAndUnit("/shield/cavityRadius", this);
  fCavityRadiusCmd->SetGuidance("Inner radius of the shield shell (must be > target radius).");
  fCavityRadiusCmd->SetParameterName("radius", false);
  fCavityRadiusCmd->SetRange("radius>0.");
  fCavityRadiusCmd->SetUnitCategory("Length");
  fCavityRadiusCmd->SetDefaultUnit("mm");
  fCavityRadiusCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fCavityRadiusCmd->SetToBeBroadcasted(false);

  fPrintCmd = new G4UIcmdWithoutParameter("/shield/print", this);
  fPrintCmd->SetGuidance("Print the current geometry parameters.");
  fPrintCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fPrintCmd->SetToBeBroadcasted(false);
}

DetectorMessenger::~DetectorMessenger()
{
  delete fThicknessCmd;
  delete fMaterialCmd;
  delete fTargetMaterialCmd;
  delete fTargetRadiusCmd;
  delete fCavityRadiusCmd;
  delete fPrintCmd;
  delete fDir;
}

void DetectorMessenger::SetNewValue(G4UIcommand* command, G4String value)
{
  if (command == fThicknessCmd) {
    fDetector->SetShieldThickness(fThicknessCmd->GetNewDoubleValue(value));
  } else if (command == fMaterialCmd) {
    fDetector->SetShieldMaterial(value);
  } else if (command == fTargetMaterialCmd) {
    fDetector->SetTargetMaterial(value);
  } else if (command == fTargetRadiusCmd) {
    fDetector->SetTargetRadius(fTargetRadiusCmd->GetNewDoubleValue(value));
  } else if (command == fCavityRadiusCmd) {
    fDetector->SetCavityRadius(fCavityRadiusCmd->GetNewDoubleValue(value));
  } else if (command == fPrintCmd) {
    fDetector->PrintParameters();
  }
}
