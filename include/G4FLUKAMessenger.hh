#ifndef GEANT4_G4FLUKAMESSENGER_HH
#define GEANT4_G4FLUKAMESSENGER_HH

#include "G4String.hh"
#include "G4UImessenger.hh"

class G4FLUKALoader;
class G4UIcmdWithAString;
class G4UIcmdWithoutParameter;
class G4UIdirectory;
class G4UIcommand;

class G4FLUKAMessenger : public G4UImessenger
{
public:
  explicit G4FLUKAMessenger(G4FLUKALoader* loader);
  ~G4FLUKAMessenger() override;

  void SetNewValue(G4UIcommand* command, G4String value) override;

private:
  G4FLUKALoader* fLoader;
  G4UIdirectory* fDirectory;

  G4UIcmdWithoutParameter* fPrintBodiesCommand;
  G4UIcmdWithoutParameter* fPrintRotdefisCommand;
  G4UIcmdWithoutParameter* fPrintRegionsCommand;

  G4UIcmdWithAString* fPrintBodyCommand;
  G4UIcmdWithAString* fPrintRotdefiCommand;
  G4UIcmdWithAString* fPrintRegionCommand;
};

#endif
