// cubesat_shield.cc
// -----------------------------------------------------------------------------
// CubeSat radiation-shielding study: dose in a silicon target at the centre of
// a spherical shield, exposed to an isotropic orbital radiation spectrum.
//
// Usage:
//   ./cubesat_shield                         interactive session with visualisation
//   ./cubesat_shield -m run.mac              batch mode
//   ./cubesat_shield -m run.mac -t 4         batch, 4 threads
//   ./cubesat_shield -m run.mac -p QBBC      choose a reference physics list
//
// Default physics list: FTFP_BERT_EMZ (FTFP_BERT hadronics + EM option 4,
// the most accurate standard electromagnetic set for dose calculations).
// -----------------------------------------------------------------------------
#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

#include "G4PhysListFactory.hh"
#include "G4RunManager.hh"
#include "G4RunManagerFactory.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VModularPhysicsList.hh"
#include "G4VisExecutive.hh"

#include <string>

namespace
{
void PrintUsage()
{
  G4cerr << "\nUsage: cubesat_shield [-m macro] [-t nThreads] [-p physicsList]\n"
         << "  -m  macro file (batch mode); without it an interactive session starts\n"
         << "  -t  number of worker threads (default: Geant4 default)\n"
         << "  -p  reference physics list (default: FTFP_BERT_EMZ)\n"
         << G4endl;
}
}  // namespace

int main(int argc, char** argv)
{
  G4String macro;
  G4int nThreads = 0;
  G4String physicsName = "FTFP_BERT_EMZ";

  for (G4int i = 1; i < argc; i += 2) {
    const G4String key = argv[i];
    if (i + 1 >= argc) {
      PrintUsage();
      return 1;
    }
    const G4String value = argv[i + 1];
    if (key == "-m") {
      macro = value;
    } else if (key == "-t") {
      try {
        nThreads = std::stoi(value);
      } catch (...) {
        PrintUsage();
        return 1;
      }
    } else if (key == "-p") {
      physicsName = value;
    } else {
      PrintUsage();
      return 1;
    }
  }

  G4UIExecutive* ui = nullptr;
  if (macro.empty()) {
    ui = new G4UIExecutive(argc, argv);
  }

  auto* runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
  if (nThreads > 0) {
    runManager->SetNumberOfThreads(nThreads);
  }

  auto* detector = new DetectorConstruction();
  runManager->SetUserInitialization(detector);

  G4PhysListFactory factory;
  if (!factory.IsReferencePhysList(physicsName)) {
    G4cerr << "Unknown reference physics list: " << physicsName << G4endl;
    delete ui;
    delete runManager;
    return 1;
  }
  G4VModularPhysicsList* physics = factory.GetReferencePhysList(physicsName);
  physics->SetVerboseLevel(0);
  runManager->SetUserInitialization(physics);

  runManager->SetUserInitialization(new ActionInitialization(detector));

  G4UImanager* uiManager = G4UImanager::GetUIpointer();
  G4VisManager* visManager = nullptr;

  if (ui == nullptr) {
    uiManager->ApplyCommand("/control/execute " + macro);
  } else {
    visManager = new G4VisExecutive("warnings");
    visManager->Initialize();
    uiManager->ApplyCommand("/control/execute macros/vis.mac");
    ui->SessionStart();
    delete ui;
  }

  delete visManager;
  delete runManager;
  return 0;
}
