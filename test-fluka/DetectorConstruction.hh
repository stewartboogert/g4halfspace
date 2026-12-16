#pragma once

#include "G4VUserDetectorConstruction.hh"

#include "G4HalfSpaceSolid.hh"
#include "G4FLUKALoader.hh"

class G4HalfSpaceSolid;

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
  DetectorConstruction(G4HalfSpaceSolid *hss);
  DetectorConstruction(G4FLUKALoader *fl);

  virtual G4VPhysicalVolume* Construct();

private:
  G4HalfSpaceSolid *_hss;
  G4FLUKALoader *_fl;

  G4VPhysicalVolume* fWorld;
};