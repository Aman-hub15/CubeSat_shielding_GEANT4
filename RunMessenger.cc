// RunMessenger.cc
#include "RunMessenger.hh"

#include "RunAction.hh"

#include "G4UIcmdWithAString.hh"
#include "G4UIdirectory.hh"

RunMessenger::RunMessenger(RunAction* runAction) : fRunAction(runAction)
{
  fDir = new G4UIdirectory("/output/");
  fDir->SetGuidance("Result file settings.");

  fFileCmd = new G4UIcmdWithAString("/output/file", this);
  fFileCmd->SetGuidance("CSV file to which one result line per run is appended.");
  fFileCmd->SetParameterName("file", false);
  fFileCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fFileCmd->SetToBeBroadcasted(false);

  fLabelCmd = new G4UIcmdWithAString("/output/label", this);
  fLabelCmd->SetGuidance("Label written in the first CSV column (e.g. trapped_protons).");
  fLabelCmd->SetParameterName("label", false);
  fLabelCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
  fLabelCmd->SetToBeBroadcasted(false);
}

RunMessenger::~RunMessenger()
{
  delete fFileCmd;
  delete fLabelCmd;
  delete fDir;
}

void RunMessenger::SetNewValue(G4UIcommand* command, G4String value)
{
  if (command == fFileCmd) {
    fRunAction->SetOutputFile(value);
  } else if (command == fLabelCmd) {
    fRunAction->SetLabel(value);
  }
}
