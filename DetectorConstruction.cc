// DetectorConstruction.cc
#include "DetectorConstruction.hh"

#include "DetectorMessenger.hh"

#include "G4Box.hh"
#include "G4Colour.hh"
#include "G4GeometryManager.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4Orb.hh"
#include "G4PVPlacement.hh"
#include "G4PhysicalConstants.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4RunManager.hh"
#include "G4SolidStore.hh"
#include "G4Sphere.hh"
#include "G4SystemOfUnits.hh"
#include "G4UnitsTable.hh"
#include "G4VisAttributes.hh"

DetectorConstruction::DetectorConstruction()
  : fShieldThickness(1.0 * mm),
    fCavityRadius(5.0 * mm),
    fTargetRadius(2.0 * mm),
    fSourceGap(1.0 * um)
{
  fShieldMaterial = FindMaterial(fShieldMaterialName);
  fTargetMaterial = FindMaterial(fTargetMaterialName);
  if (fShieldMaterial == nullptr || fTargetMaterial == nullptr) {
    G4Exception("DetectorConstruction::DetectorConstruction()", "Shield001", FatalException,
                "Default NIST materials G4_Al / G4_Si could not be built.");
  }
  fMessenger = new DetectorMessenger(this);
}

DetectorConstruction::~DetectorConstruction()
{
  delete fMessenger;
}

G4Material* DetectorConstruction::FindMaterial(const G4String& name) const
{
  return G4NistManager::Instance()->FindOrBuildMaterial(name);
}

void DetectorConstruction::RequestRebuild() const
{
  // Safe to call in PreInit and Idle states; the geometry is rebuilt at the
  // start of the next run (workers pick up the new geometry automatically).
  G4RunManager::GetRunManager()->ReinitializeGeometry();
}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  // Clean old geometry when the setup is rebuilt between runs.
  G4GeometryManager::GetInstance()->OpenGeometry();
  G4PhysicalVolumeStore::GetInstance()->Clean();
  G4LogicalVolumeStore::GetInstance()->Clean();
  G4SolidStore::GetInstance()->Clean();

  G4Material* vacuum = FindMaterial("G4_Galactic");

  // ---- World ----
  const G4double worldHalf = 1.2 * GetSourceRadius() + 1.0 * cm;
  auto* worldS = new G4Box("World", worldHalf, worldHalf, worldHalf);
  auto* worldLV = new G4LogicalVolume(worldS, vacuum, "World");
  auto* worldPV = new G4PVPlacement(nullptr, G4ThreeVector(), worldLV, "World", nullptr, false, 0, true);
  worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());

  // ---- Shield: hollow sphere (skipped for an unshielded run, thickness = 0) ----
  if (fShieldThickness > 0.) {
    auto* shieldS = new G4Sphere("Shield", fCavityRadius, fCavityRadius + fShieldThickness,
                                 0., twopi, 0., pi);
    auto* shieldLV = new G4LogicalVolume(shieldS, fShieldMaterial, "Shield");
    new G4PVPlacement(nullptr, G4ThreeVector(), shieldLV, "Shield", worldLV, false, 0, true);
    auto* shieldVis = new G4VisAttributes(G4Colour(0.6, 0.6, 0.6, 0.3));
    shieldVis->SetForceSolid(true);
    shieldLV->SetVisAttributes(shieldVis);
  }

  // ---- Target: silicon sphere at the centre (dose is scored here) ----
  auto* targetS = new G4Orb("Target", fTargetRadius);
  fTargetLV = new G4LogicalVolume(targetS, fTargetMaterial, "Target");
  new G4PVPlacement(nullptr, G4ThreeVector(), fTargetLV, "Target", worldLV, false, 0, true);
  auto* targetVis = new G4VisAttributes(G4Colour(0.9, 0.2, 0.2, 1.0));
  targetVis->SetForceSolid(true);
  fTargetLV->SetVisAttributes(targetVis);

  PrintParameters();
  return worldPV;
}

G4double DetectorConstruction::GetTargetMass() const
{
  return 4.0 / 3.0 * pi * fTargetRadius * fTargetRadius * fTargetRadius * fTargetMaterial->GetDensity();
}

G4double DetectorConstruction::GetShieldArealDensity() const
{
  return fShieldThickness * fShieldMaterial->GetDensity();
}

void DetectorConstruction::PrintParameters() const
{
  G4cout << "\n---------------- Shielding geometry ----------------\n"
         << " Shield      : " << fShieldMaterialName << ", thickness "
         << G4BestUnit(fShieldThickness, "Length") << " ("
         << GetShieldArealDensity() / (g / cm2) << " g/cm2)\n"
         << " Cavity r    : " << G4BestUnit(fCavityRadius, "Length") << "\n"
         << " Target      : " << fTargetMaterialName << " sphere, r = "
         << G4BestUnit(fTargetRadius, "Length") << ", mass = "
         << G4BestUnit(GetTargetMass(), "Mass") << "\n"
         << " Source r    : " << G4BestUnit(GetSourceRadius(), "Length") << "\n"
         << "----------------------------------------------------\n"
         << G4endl;
}

void DetectorConstruction::SetShieldThickness(G4double thickness)
{
  if (thickness < 0.) {
    G4Exception("DetectorConstruction::SetShieldThickness()", "Shield002", JustWarning,
                "Negative thickness ignored.");
    return;
  }
  fShieldThickness = thickness;
  RequestRebuild();
}

void DetectorConstruction::SetShieldMaterial(const G4String& name)
{
  G4Material* mat = FindMaterial(name);
  if (mat == nullptr) {
    G4Exception("DetectorConstruction::SetShieldMaterial()", "Shield003", JustWarning,
                ("Unknown material '" + name + "', shield material unchanged.").c_str());
    return;
  }
  fShieldMaterial = mat;
  fShieldMaterialName = name;
  RequestRebuild();
}

void DetectorConstruction::SetTargetMaterial(const G4String& name)
{
  G4Material* mat = FindMaterial(name);
  if (mat == nullptr) {
    G4Exception("DetectorConstruction::SetTargetMaterial()", "Shield004", JustWarning,
                ("Unknown material '" + name + "', target material unchanged.").c_str());
    return;
  }
  fTargetMaterial = mat;
  fTargetMaterialName = name;
  RequestRebuild();
}

void DetectorConstruction::SetTargetRadius(G4double radius)
{
  if (radius <= 0. || radius >= fCavityRadius) {
    G4Exception("DetectorConstruction::SetTargetRadius()", "Shield005", JustWarning,
                "Target radius must be > 0 and smaller than the cavity radius; ignored.");
    return;
  }
  fTargetRadius = radius;
  RequestRebuild();
}

void DetectorConstruction::SetCavityRadius(G4double radius)
{
  if (radius <= fTargetRadius) {
    G4Exception("DetectorConstruction::SetCavityRadius()", "Shield006", JustWarning,
                "Cavity radius must be larger than the target radius; ignored.");
    return;
  }
  fCavityRadius = radius;
  RequestRebuild();
}
