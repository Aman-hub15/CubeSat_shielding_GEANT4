// SourceMessenger.cc
#include "SourceMessenger.hh"

#include "PrimaryGeneratorAction.hh"

#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIdirectory.hh"

SourceMessenger::SourceMessenger(PrimaryGeneratorAction* generator) : fGenerator(generator)
{
  fDir = new G4UIdirectory("/source/");
  fDir->SetGuidance("Isotropic radiation source around the shield.");

  fParticleCmd = new G4UIcmdWithAString("/source/particle", this);
  fParticleCmd->SetGuidance("Primary particle (e.g. proton, e-, alpha).");
  fParticleCmd->SetParameterName("particle", false);
  fParticleCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fSpectrumCmd = new G4UIcmdWithAString("/source/spectrum", this);
  fSpectrumCmd->SetGuidance("Two-column spectrum file: energy [MeV], differential flux [per MeV].");
  fSpectrumCmd->SetGuidance("Use 'none' to switch back to a mono-energetic source.");
  fSpectrumCmd->SetParameterName("file", false);
  fSpectrumCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

  fMonoEnergyCmd = new G4UIcmdWithADoubleAndUnit("/source/monoEnergy", this);
  fMonoEnergyCmd->SetGuidance("Energy used when no spectrum is loaded.");
  fMonoEnergyCmd->SetParameterName("energy", false);
  fMonoEnergyCmd->SetRange("energy>0.");
  fMonoEnergyCmd->SetUnitCategory("Energy");
  fMonoEnergyCmd->SetDefaultUnit("MeV");
  fMonoEnergyCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

SourceMessenger::~SourceMessenger()
{
  delete fParticleCmd;
  delete fSpectrumCmd;
  delete fMonoEnergyCmd;
  delete fDir;
}

void SourceMessenger::SetNewValue(G4UIcommand* command, G4String value)
{
  if (command == fParticleCmd) {
    fGenerator->SetParticle(value);
  } else if (command == fSpectrumCmd) {
    fGenerator->SetSpectrumFile(value);
  } else if (command == fMonoEnergyCmd) {
    fGenerator->SetMonoEnergy(fMonoEnergyCmd->GetNewDoubleValue(value));
  }
}
