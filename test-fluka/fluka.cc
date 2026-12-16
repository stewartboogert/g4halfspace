#include "G4HalfSpaceSolid.hh"
#include "G4HalfSpaceReader.hh"
#include "G4FLUKALoader.hh"

#include "G4RunManagerFactory.hh"
#include "G4Types.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4ios.hh"

#include "FTFP_BERT.hh"
#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

int main(int argc, char** argv)
{
  std::string file_name;

  G4HalfSpaceSolid *solid = nullptr;

  if(argc == 1 || argc > 4) {
    std::cout << "./g4fluka filename region_name" << std::endl;
    exit(1);
  }

  // First argument is file name
  if(argc >= 2) {
    file_name = argv[1];
  }

  // Halfspace file
  G4FLUKALoader loader(file_name);

  if (argc >= 3) {
    auto fluka_region = argv[2];
    solid = loader.GetSolid(fluka_region);
  }

  // Check solid
#if 0
  if(solid == nullptr) {
    G4cout << "Solid is nullptr!" << G4endl;
    exit(1);
  }
#endif

  auto* runManager = G4RunManagerFactory::CreateRunManager();

  if (argc == 3)
    runManager->SetUserInitialization(new DetectorConstruction(solid));
  else if (argc == 2)
    runManager->SetUserInitialization(new DetectorConstruction(&loader));

  runManager->SetUserInitialization(new ActionInitialization());
  runManager->SetUserInitialization(new FTFP_BERT);

  runManager->Initialize();

  // Initialize visualization
  G4VisManager* visManager = new G4VisExecutive;
  visManager->Initialize();

  // Get the pointer to the User Interface manager
  G4UImanager* UImanager = G4UImanager::GetUIpointer();

  runManager->BeamOn(0);

  if (argc == 5)  // batch mode
  {
      G4String command = "/control/execute ";
      G4String fileName = argv[4];
      UImanager->ApplyCommand(command + fileName);
  }
  else  // interactive mode
  {
      G4UIExecutive* ui = new G4UIExecutive(argc, argv);
      UImanager->ApplyCommand("/control/execute vis.mac");
      ui->SessionStart();
      delete ui;
  }

  delete visManager;
  delete runManager;

  return 0;
}
