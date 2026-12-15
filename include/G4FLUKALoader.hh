#ifndef GEANT4_G4FLUKALOADER_HH
#define GEANT4_G4FLUKALOADER_HH

#include "G4String.hh"
#include "G4Types.hh"

#include "G4FLUKAMessenger.hh"

#include "G4HalfSpaceSolid.hh"
#include "G4VHalfSpace.hh"

#include <G4AffineTransform.hh>
#include <G4PVPlacement.hh>

#include <array>
#include <cstddef>
#include <vector>
#include <unordered_set>
#include <map>

class G4FLUKALoader
{
public:

  std::unordered_set<std::string> fluka_keywords {
    // Setup / control
    "TITLE", "GLOBAL", "DEFAULTS", "COMMENT", "FREE", "FIXED", "START", "STOP",
    "RANDOMIZ", "GEOBEGIN", "GEOEND", "END",

    // Beam / source
    "BEAM", "BEAMPOS", "BEAMAXES", "SOURCE", "SPECSOUR", "GCR-SPE",

    // Materials / geometry assignment
    "MATERIAL", "COMPOUND", "MAT-PROP", "ASSIGNMA", "LATTICE", "ROT-DEFI",
    "ROTPRBIN", "CORRFACT",

    // Physics
    "PHYSICS", "EMF", "EMFCUT", "EMFFIX", "EMFFLUO", "EMF-BIAS", "PAIRBREM",
    "PHOTONUC", "MUPHOTON", "IONFLUCT", "IONTRANS", "MULSOPT", "DELTARAY",
    "PART-THR", "THRESHOL", "LOW-NEUT", "LOW-PWXS", "LOW-DOWN", "COMPSCAT",
    "TCQUENCH", "MCSTHRES", "STEPSIZE", "TIME-CUT", "RADDECAY", "DCYTIMES",
    "DCYSCORE", "IRRPROFI", "EXPTRANS",

    // Fields
    "MGNFIELD",

    // Biasing
    "BIASING", "LAM-BIAS", "LOW-BIAS", "WW-FACTO", "WW-THRESH", "WW-PROFI",

    // Scoring
    "SCORE", "AUXSCORE", "USRBIN", "USRBDX", "USRTRACK", "USRCOLL", "USRYIELD",
    "RESNUCLE", "DETECT", "EVENTBIN", "EVENTDAT", "TPSSCORE",

    // User routines / I/O / misc
    "USERDUMP", "USRICALL", "USROCALL", "USRGCALL", "USERWEIG", "OPEN",
    "CLOSE", "PRINT", "PLOTGEOM"
  };

  std::unordered_set<std::string> body_keywords {
    // Basic solids
    "ARB",  // arbitrary convex polyhedron (6 to 8 vertices)
    "BOX",  // arbitrarily oriented rectangular parallelepiped
    "RPP",  // rectangular parallelepiped, axis-aligned
    "RAW",  // right angle wedge
    "WED",  // right angle wedge (alias of RAW)
    "SPH",  // sphere
    "ELL",  // ellipsoid of revolution
    "TRC",  // truncated right circular cone
    "RCC",  // right circular cylinder (arbitrary axis)
    "REC",  // right elliptical cylinder (arbitrary axis)

    // Infinite cylinders
    "XCC", "YCC", "ZCC",  // circular, parallel to x/y/z
    "XEC", "YEC", "ZEC",  // elliptical, parallel to x/y/z

    // Infinite half-spaces (planes)
    "XYP", "XZP", "YZP",  // perpendicular to z, y, x
    "PLA",                // arbitrary plane

    // Generic quadric
    "QUA"
  };

  enum operation {
    inside,
    outside
  };

  struct Card
  {
    G4String keyword;
    std::array<G4String, 6> what;
    G4String sDum;
    G4String raw;
    std::size_t lineNumber = 0;

    void Parse(std::string &, std::istringstream &, bool free);
    G4double WhatAsDouble(std::size_t index) const;
    void Print() const;

    std::vector<G4String> fTransformStack;
  };

  struct Body {
    G4String keyword;
    G4String name; // TODO get better name
    std::vector<G4double> params;
    std::vector<G4String> transform;

    void Parse(std::string &, std::istringstream &,
               bool free, bool high_precision);
    void Print() const;
  };

  struct Rot_defi {

    G4int index;
    G4String name;

    enum axis {
      xaxis, yaxis, zaxis
    };

    axis eAxis = zaxis;
    G4double polar = 0;
    G4double azimuthal = 0;
    G4double x = 0;
    G4double y = 0;
    G4double z = 0;
    G4double scale = 1;

    void fromCard(const Card &c);
    void toGeant4RotationAndTranslation(G4RotationMatrix &r,
                                        G4ThreeVector &translation);
    void Print();
  };

  struct Zone {
    std::vector<std::pair<operation, G4String>> opAndBodies;

    void Parse(std::string &, std::istringstream &, bool free);
    void Print() const;
  };

  struct Region {
    G4String name;
    G4int n;

    std::vector<Zone> zones;
    std::size_t lineNumber = 0;

    void Parse(std::string &, std::istringstream &, bool free);
    void Print() const;
  };


  struct FileInfo
  {
    std::size_t nLine = 0;
    std::size_t nCards = 0;
    std::size_t nTransform = 0;
    std::size_t nBodies = 0;
    std::size_t nRegions = 0;
    std::size_t nAssignments = 0;

    std::size_t nARB = 0;
    std::size_t nBOX = 0;
    std::size_t nRPP = 0;
    std::size_t nRAW = 0;
    std::size_t nWED = 0;
    std::size_t nSPH = 0;
    std::size_t nELL = 0;
    std::size_t nTRC = 0;
    std::size_t nRCC = 0;
    std::size_t nREC = 0;
    std::size_t nXCC = 0;
    std::size_t nYCC = 0;
    std::size_t nZCC = 0;
    std::size_t nXEC = 0;
    std::size_t nYEC = 0;
    std::size_t nZEC = 0;
    std::size_t nXYP = 0;
    std::size_t nXZP = 0;
    std::size_t nYZP = 0;
    std::size_t nPLA = 0;
    std::size_t nQUA = 0;

    void Print() const;
  };

  G4FLUKALoader();
  G4FLUKALoader(const G4String& filename);
  ~G4FLUKALoader();

  void Load(const G4String& filename);
  void LoadText(const G4String& text);

  const std::vector<Card>& Cards() const;
  const std::vector<Body>& Bodies() const;
  const std::vector<Region>& Regions() const;


  const FileInfo& GetFileInfo() const;

  std::map<G4String, Body> GetBodyMap();
  std::map<G4String, std::vector<Rot_defi>> GetRot_defiMap();
  std::map<G4String, Region> GetRegionMap();

  G4FLUKALoader::Body GetBody(const G4String& name);
  std::vector<Rot_defi> GetRot_defi(const G4String& name);
  G4FLUKALoader::Region GetRegion(const G4String& name);

  G4HalfSpaceSolid* GetSolid(const G4String& name);
  G4PVPlacement* GetPVPlacement(const G4String& region_name);

private:
  void Construct();
  void ConstructTransformations();
  void ConstructBodies();
  void ConstructRegions();

  bool isAllowedCard(std::string card) const;

  G4FLUKAMessenger *messenger;

  FileInfo fFileInfo;
  std::vector<Card> fCards;
  std::vector<Body> fBodies;
  std::map<G4String, Body>  fBodyMap;
  std::vector<Region> fRegions;
  std::map<G4String, Region> fRegionMap;
  std::map<G4String, std::vector<Rot_defi>> fRotdefiMap;
  std::vector<G4String> fTransformStack;

  std::map<G4String, G4AffineTransform*> fTransformMap;
  std::map<G4String, G4VHalfSpace*> fSurfaceMap;
  std::map<G4String, G4HalfSpaceSolid*> fSolidMap;
};

#endif
