// DetectorConstruction.hh
// -----------------------------------------------------------------------------
// Spherical shielding geometry used for dose-depth studies (the same
// "solid sphere / centre of a spherical shell" configuration as SHIELDOSE-2):
//
//   World (G4_Galactic)
//     └─ Shield : hollow sphere, inner radius = cavity radius,
//                  outer radius = cavity radius + shield thickness
//     └─ Target : small sphere (default 2 mm radius, G4_Si) at the centre,
//                  standing in for a silicon chip; dose is scored here.
//
// The particle source is a sphere just outside the shield
// (radius = outer radius + 1 micrometre), see PrimaryGeneratorAction.
// All dimensions and materials can be changed between runs with /shield/...
// -----------------------------------------------------------------------------
#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

#include "G4String.hh"
#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"

class DetectorMessenger;
class G4LogicalVolume;
class G4Material;
class G4VPhysicalVolume;

class DetectorConstruction : public G4VUserDetectorConstruction
{
  public:
    DetectorConstruction();
    ~DetectorConstruction() override;

    G4VPhysicalVolume* Construct() override;

    // Setters (used by DetectorMessenger); each one triggers a geometry rebuild.
    void SetShieldThickness(G4double thickness);
    void SetShieldMaterial(const G4String& name);
    void SetTargetMaterial(const G4String& name);
    void SetTargetRadius(G4double radius);
    void SetCavityRadius(G4double radius);

    // Getters
    G4double GetShieldThickness() const { return fShieldThickness; }
    G4double GetCavityRadius() const { return fCavityRadius; }
    G4double GetTargetRadius() const { return fTargetRadius; }
    G4double GetShieldOuterRadius() const { return fCavityRadius + fShieldThickness; }
    G4double GetSourceRadius() const { return GetShieldOuterRadius() + fSourceGap; }
    G4double GetTargetMass() const;
    G4double GetShieldArealDensity() const;   // thickness x density
    const G4String& GetShieldMaterialName() const { return fShieldMaterialName; }
    const G4String& GetTargetMaterialName() const { return fTargetMaterialName; }
    const G4LogicalVolume* GetTargetLV() const { return fTargetLV; }

    void PrintParameters() const;

  private:
    G4Material* FindMaterial(const G4String& name) const;
    void RequestRebuild() const;

    G4double fShieldThickness;
    G4double fCavityRadius;
    G4double fTargetRadius;
    G4double fSourceGap;

    G4String fShieldMaterialName = "G4_Al";
    G4String fTargetMaterialName = "G4_Si";
    G4Material* fShieldMaterial = nullptr;
    G4Material* fTargetMaterial = nullptr;

    G4LogicalVolume* fTargetLV = nullptr;
    DetectorMessenger* fMessenger = nullptr;
};

#endif
