#include "DetectorConstruction.hh"

#include "G4NistManager.hh"
#include "G4Box.hh"

#include "G4HalfSpaceSolid.hh"

#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"

DetectorConstruction::DetectorConstruction(G4HalfSpaceSolid *hss) {
    _hss = hss;
    _fl = nullptr;
}

DetectorConstruction::DetectorConstruction(G4FLUKALoader *fl) {
    _hss = nullptr;
    _fl = fl;
}

G4VPhysicalVolume* DetectorConstruction::Construct() {

    //////////////////////////////
    // Get nist material manager
    G4NistManager* nist = G4NistManager::Instance();

    //////////////////////////////
    // Envelope parameters
    G4double env_sizeXY = 1000*cm, env_sizeZ = 1000*cm;
    G4Material* env_mat = nist->FindOrBuildMaterial("G4_Al");

    //////////////////////////////
    // World
    G4double world_sizeXY = env_sizeXY;
    G4double world_sizeZ  = env_sizeZ;
    G4Material* world_mat = nist->FindOrBuildMaterial("G4_Galactic");

    auto solidWorld = new G4Box("World",
                              0.5 * world_sizeXY,
                              0.5 * world_sizeXY,
                              0.5 * world_sizeZ);

    auto logicWorld = new G4LogicalVolume(solidWorld,
                                        world_mat,
                                        "World");

    auto physWorld = new G4PVPlacement(nullptr,
                                     G4ThreeVector(),
                                     logicWorld,
                                     "World",
                                     nullptr,
                                     false,
                                     0,
                                     false);


    if (_hss != nullptr) {
        std::cout << "DetectorConstruction::Construct" << _hss << std::endl;

        if (_hss == nullptr) {
            return physWorld;
        }

        auto logicHSS = new G4LogicalVolume(_hss,
                                          env_mat,
                                          "hss");

        auto physHSS = new G4PVPlacement(nullptr,
                                       G4ThreeVector(),
                                       logicHSS,
                                       "physHSS",
                                        logicWorld,
                                        //nullptr,
                                       false,
                                       0,
                                       false);
    }

    if (_fl != nullptr) {
        auto rm = _fl->GetRegionMap();
        for (auto r : rm ) {
            auto s = _fl->GetSolid(r.first);

            auto logicHSS = new G4LogicalVolume(s,
                                                env_mat,
                                                r.first+"_solid");

            auto physHSS = new G4PVPlacement(nullptr,
                                           G4ThreeVector(),
                                           logicHSS,
                                           r.first+"_phys",
                                            logicWorld,
                                            //nullptr,
                                           false,
                                           0,
                                           false);

        }

    }
    return physWorld;
}