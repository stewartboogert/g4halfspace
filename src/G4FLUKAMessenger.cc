#include "G4FLUKAMessenger.hh"

#include "G4FLUKALoader.hh"
#include "G4UIcmdWithAString.hh"
#include "G4UIcmdWithoutParameter.hh"
#include "G4UIdirectory.hh"
#include "G4UIcommand.hh"

#include <stdexcept>

G4FLUKAMessenger::G4FLUKAMessenger(G4FLUKALoader* loader)
  : fLoader(loader),
    fDirectory(nullptr),
    fPrintBodiesCommand(nullptr),
    fPrintRotdefisCommand(nullptr),
    fPrintRegionsCommand(nullptr),
    fPrintBodyCommand(nullptr),
    fPrintRotdefiCommand(nullptr),
    fPrintRegionCommand(nullptr)
{
  if (fLoader == nullptr) {
    throw std::invalid_argument("G4FLUKAMessenger requires a G4FLUKALoader");
  }

  fDirectory = new G4UIdirectory("/fluka/");
  fDirectory->SetGuidance("Commands for the FLUKA loader.");

  fPrintBodiesCommand = new G4UIcmdWithoutParameter("/fluka/print_bodies", this);
  fPrintBodiesCommand->SetGuidance("Print bodies");

  fPrintRotdefisCommand = new G4UIcmdWithoutParameter("/fluka/print_rotdefis", this);
  fPrintRotdefisCommand->SetGuidance("Print rotdefis");

  fPrintRegionsCommand = new G4UIcmdWithoutParameter("/fluka/print_regions", this);
  fPrintRegionsCommand->SetGuidance("Print regions");

  fPrintBodyCommand = new G4UIcmdWithAString("/fluka/print_body", this);
  fPrintBodyCommand->SetGuidance("Print body");
  fPrintBodyCommand->SetParameterName("body", false);

  fPrintRotdefiCommand = new G4UIcmdWithAString("/fluka/print_rotdefi", this);
  fPrintRotdefiCommand->SetGuidance("Print rotdefi");
  fPrintRotdefiCommand->SetParameterName("rotdefi", false);

  fPrintRegionCommand = new G4UIcmdWithAString("/fluka/print_region", this);
  fPrintRegionCommand->SetGuidance("Print region");
  fPrintRegionCommand->SetParameterName("region", false);
}

G4FLUKAMessenger::~G4FLUKAMessenger()
{
  delete fPrintBodyCommand;
  delete fPrintRotdefiCommand;
  delete fPrintRegionCommand;
  delete fDirectory;
}

void G4FLUKAMessenger::SetNewValue(G4UIcommand* command, G4String value)
{
  if (command == fPrintBodiesCommand) {
    auto bm = fLoader->GetBodyMap();
    for (auto p : bm) {
      G4cout << p.first << " ";
    }
    G4cout << G4endl;
  }
  else if (command == fPrintRotdefisCommand) {
    auto rm = fLoader->GetRot_defiMap();
    for (auto r : rm) {
      G4cout << r.first << " ";
    }
    G4cout << G4endl;
  }
  else if (command == fPrintRegionsCommand) {
    auto rm = fLoader->GetRegionMap();
    for (auto r : rm) {
      G4cout << r.first << " ";
    }
    G4cout << G4endl;
  }
  else if (command == fPrintBodyCommand) {
    try {
      auto body = fLoader->GetBody(value);
      body.Print();
    }
    catch (...) {
      G4cout << value + " not found" << G4endl;;
    }
  }
  else if (command == fPrintRotdefiCommand) {
    try {
      auto rotdefi = fLoader->GetRot_defi(value);
      for (auto rd : rotdefi) {
        rd.Print();
      }
    }
    catch (...) {
      G4cout << value + " not found" << G4endl;;
    }
  }
  else if (command == fPrintRegionCommand) {
    try {
      auto region = fLoader->GetRegion(value);
      region.Print();
    }
    catch (...) {
      G4cout << value + " not found" << G4endl;;
    }
  }
}
