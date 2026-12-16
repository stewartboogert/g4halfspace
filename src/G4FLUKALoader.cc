#include "G4FLUKALoader.hh"
#include "G4FLUKAMessenger.hh"


#include "G4HalfSpaceSolid.hh"
#include "G4HalfSpacePlane.hh"
#include "G4HalfSpaceRBox.hh"
#include "G4HalfSpaceCircularCylinder.hh"
#include "G4HalfSpaceCircularCone.hh"
#include "G4HalfSpaceEllipticCylinder.hh"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>


namespace {
  std::string to_upper(std::string s) {
    for (char& c : s) c = std::toupper(static_cast<unsigned char>(c));
    return s;
  }

  std::vector<std::string> split(const std::string& s, char delim = ',') {
    std::vector<std::string> parts;
    std::istringstream iss(s);
    std::string item;
    while (std::getline(iss, item, delim)) {
      if (item.empty()) continue;
      parts.push_back(item);
    }
    return parts;
  }

  std::string compound(const std::string line, std::istringstream &input) {
    // compound lines
    G4String compound = line;
    G4String nextline;

    while (1) {
      std::streampos pos = input.tellg(); // get current position

      std::getline(input, nextline);

      if (nextline.empty()) break;

      if (nextline[0] == ' ') { // next line is empty so compound
        compound += nextline;
      }
      else { // next line is not part of region so go back
        input.seekg(pos);
        break;
      }
    }

    return compound;
  }

  std::string removeChar(std::string s, char c)
  {
    s.erase(std::remove(s.begin(), s.end(), c), s.end());
    return s;
  }

  std::string collapseWhitespace(const std::string& in)
  {
    std::string out;
    out.reserve(in.size());
    bool prevSpace = false;

    for (unsigned char c : in) {
      if (std::isspace(c)) {
        if (!prevSpace) out.push_back(' ');
        prevSpace = true;
      } else {
        out.push_back(c);
        prevSpace = false;
      }
    }

    // optional: trim leading/trailing space
    if (!out.empty() && out.front() == ' ') out.erase(out.begin());
    if (!out.empty() && out.back()  == ' ') out.pop_back();

    return out;
  }

  std::string checkRegionFormat(std::string &in) {

    /*
     * Check for spaces between operator,body pairs e.g. +body1+body2 -> +body1 -body2
     */

    std::string newRegion = "";
    for (auto i=0;i<in.size();i++) {
      if (i>= 1 && in[i] == '-' && in[i-1] != ' ') {
        newRegion += ' ';
      }
      if (i>= 1 && in[i] == '+' && in[i-1] != ' ') {
        newRegion += ' ';
      }
      newRegion += in[i];
    }

    return newRegion;

  }

  G4double whatAsDouble(std::string what) {
    if (what.empty()) {
      return 0;
    }
    else {
      try {
        return std::stod(what);
      }
      catch (...) {
        return 0;
      }
    }
  }

}
void G4FLUKALoader::FileInfo::Print() const
{
  std::cout << "Lines: " << nLine << std::endl;
  std::cout << "Cards: " << nCards << std::endl;
  std::cout << "Transforms: " << nTransform << std::endl;
  std::cout << "Bodies: " << nBodies << std::endl;
  std::cout << "Regions: " << nRegions << std::endl;
  std::cout << "Assignments: " << nAssignments << std::endl;

  std::cout << "ARB: " << nARB << std::endl;
  std::cout << "BOX: " << nBOX << std::endl;
  std::cout << "RPP: " << nRPP << std::endl;
  std::cout << "RAW: " << nRAW << std::endl;
  std::cout << "WED: " << nWED << std::endl;
  std::cout << "SPH: " << nSPH << std::endl;
  std::cout << "ELL: " << nELL << std::endl;
  std::cout << "TRC: " << nTRC << std::endl;
  std::cout << "RCC: " << nRCC << std::endl;
  std::cout << "REC: " << nREC << std::endl;
  std::cout << "XCC: " << nXCC << std::endl;
  std::cout << "YCC: " << nYCC << std::endl;
  std::cout << "ZCC: " << nZCC << std::endl;
  std::cout << "XEC: " << nXEC << std::endl;
  std::cout << "YEC: " << nYEC << std::endl;
  std::cout << "ZEC: " << nZEC << std::endl;
  std::cout << "XYP: " << nXYP << std::endl;
  std::cout << "XZP: " << nXZP << std::endl;
  std::cout << "YZP: " << nYZP << std::endl;
  std::cout << "PLA: " << nPLA << std::endl;
  std::cout << "QUA: " << nQUA << std::endl;
}

void G4FLUKALoader::Card::Parse(std::string &line, std::istringstream &input, bool free)
{

  keyword = line.substr(0, 8);

  if (free) {
    // try splitting on ","
    auto split_line = split(line,',');
    if (split_line.size() > 0) {
      for (auto i =0; i<7; i++) {
        what[i] = split_line[i+1];
      }
      if (split_line.size() == 8) {
        sDum = collapseWhitespace(split_line[7]);
      }
      return;
    }

    // try splitting on " "
    split_line = split(line,' ');
    if (split_line.size() > 0) {
      return;
    }


  }
  else {
    // TODO implement FIXED cards
  }

}

G4double G4FLUKALoader::Card::WhatAsDouble(std::size_t index) const
{
  return 0.0;
}

void G4FLUKALoader::Card::Print() const {
  std::cout << keyword << ", " << what[0] << ", " << what[1] << ", " << what[2] << ", "
                               << what[3] << ", " << what[4] << ", " << what[5] << ", " << sDum << std::endl;
}

void G4FLUKALoader::Body::Parse(std::string &line, std::istringstream &input,
                                bool free, bool high_precision) {
  auto ss = std::istringstream(line);
  ss >> keyword;

  if (free) {
    auto compound_line = compound(line, input);
    auto split_line = split(compound_line, ' ');
    name = split_line[1];
    //std::cout << name << std::endl;
    auto nparameter = split_line.size()-2;
    for (auto i =0; i<nparameter; i++) {
      params.emplace_back(std::stod(split_line[i+2].c_str()));
    }

  }
  else {
    // TODO imlement fixed body
  }
}

void G4FLUKALoader::Body::Print() const {
  G4cout << keyword << ", " << name << " ";
  for (auto p : params) {
    G4cout << p << ", ";
  }
  if (transform.size() == 0) {
    G4cout << "no transform";
  }
  else {
    for (auto t : transform) {
      G4cout << t << ", ";
    }
  }

  G4cout << std::endl;
}

void G4FLUKALoader::Rot_defi::fromCard(const Card &c) {
  auto what1 = std::stoi(c.what[0]);
  auto i =-1;
  auto j =-1;

  if (what1 > 0 && what1 <= 100) { // i = what0, j =0
    i = 0;
    j = (int)(what1/100);
  }
  else if (what1 > 100 && what1 <=1000) { // what0 = i + j * 100
    i = what1 % 100;
    j = (what1 - i)/100;
  }
  else if (what1 > 1000) { // what0 = j + i*1000
    j = what1 % 1000;
    i = (what1 - j)/1000;
  }

  // transform index
  index = i;

  // transform axis
  if (j == 1) eAxis = axis::xaxis;
  else if (j == 2) eAxis = axis::yaxis;
  else if (j == 3) eAxis = axis::zaxis;

  // set variables
  polar = whatAsDouble(c.what[1]);
  azimuthal = whatAsDouble(c.what[2]);
  x = whatAsDouble(c.what[3])*10;
  y = whatAsDouble(c.what[4])*10;
  z = whatAsDouble(c.what[5])*10;

  // set name
  name = c.sDum;
}

void G4FLUKALoader::Rot_defi::toGeant4RotationAndTranslation(G4RotationMatrix &rotation,
                                                             G4ThreeVector &translation) {

  auto t = G4ThreeVector(x, y, z);
  auto r = G4RotationMatrix();

  if (eAxis == axis::xaxis) {
    r.rotateX(-azimuthal/180.*M_PI);
    r.rotateZ(-polar/180.*M_PI);
  }
  else if (eAxis == axis::yaxis) {
    r.rotateY(-azimuthal/180*M_PI);
    r.rotateX(-polar/180*M_PI);
  }
  else if (eAxis == axis::zaxis) {
    r.rotateZ(-azimuthal/180*M_PI);
    r.rotateY(-polar/180*M_PI);
  }

  t = r * t;

  rotation = r * rotation;
  translation = t + translation;
}

void G4FLUKALoader::Rot_defi::Print() {
  G4cout << name << " " << index << " " << eAxis << " "
         << polar << " " << azimuthal << " " << x << " "
         << y << " " << z << G4endl;;
}

void G4FLUKALoader::Zone::Parse(std::string &zone_string, std::istringstream &input, bool free) {
  if (free) {
    zone_string = checkRegionFormat(zone_string);
    auto bodyAndOpStrings = split(zone_string, ' ');
    for (auto bodyAndOpString : bodyAndOpStrings) {
      auto op = bodyAndOpString[0];
      auto body = bodyAndOpString.substr(1,bodyAndOpString.size()-1);
      if (op == '-') {
        opAndBodies.emplace_back(std::make_pair(operation::outside, body));
      }
      if (op == '+') {
        opAndBodies.emplace_back(std::make_pair(operation::inside, body));
      }

    }
  }
}

void G4FLUKALoader::Zone::Print() const {
  for (auto bo : opAndBodies) {
    if (bo.first == operation::outside) {
      G4cout << "-" << bo.second << " ";
    }
    else if (bo.first == operation::inside) {
      G4cout << "+" << bo.second << " ";
    }
  }
  G4cout << std::endl;
}

void G4FLUKALoader::Region::Parse(std::string &line, std::istringstream &input, bool free) {

  if (free) {
    // compound lines
    G4String compound_line = compound(line, input);
    compound_line = collapseWhitespace(compound_line);

    std::stringstream ss(compound_line);
    ss >> name >> n;

    G4String region_line;
    std::getline(ss, region_line);

    auto zone_strings = split(region_line, '|');

    for (auto zone_string : zone_strings) {
      auto z = Zone();
      z.Parse(zone_string, input, free);
      zones.emplace_back(z);
    }
  }
}

void G4FLUKALoader::Region::Print() const {
  G4cout << name << " " << n << std::endl;
  for (auto z : zones) {
    z.Print();
  }
}

G4FLUKALoader::G4FLUKALoader() {
  messenger = new G4FLUKAMessenger(this);
}

G4FLUKALoader::G4FLUKALoader(const G4String& filename) {
  messenger = new G4FLUKAMessenger(this);
  Load(filename);
}

G4FLUKALoader::~G4FLUKALoader() {
  delete messenger;
}

void G4FLUKALoader::Load(const G4String& filename)
{
  if (filename.empty()) {
    throw std::invalid_argument("G4FLUKALoader requires a FLUKA filename");
  }

  std::ifstream input(filename.c_str());
  if (!input) {
    throw std::runtime_error("Could not open FLUKA file: " +
                             std::string(filename));
  }

  std::ostringstream contents;
  contents << input.rdbuf();
  LoadText(contents.str());
  Construct();
}

void G4FLUKALoader::LoadText(const G4String& text)
{
  fFileInfo = FileInfo();
  fCards.clear();
  fRegions.clear();
  fTransform = "";

  std::string title;
  bool free = true;
  bool high_precision = false;
  std::istringstream input(text);

  while (!input.eof()) {
    std::string line;
    std::getline(input, line);

    // get first 8 characters of line
    auto keyword = line.substr(0, 8);
    auto token = line.substr(0, line.find(' '));


    // comment  line
    if (keyword[0] == '*') {
      continue;
    }
    else if (keyword == "ASSIGNMA") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
      fFileInfo.nAssignments++;
    }
    else if (to_upper(token) == "COMPOUND") {

    }
    else if (to_upper(token) == "BEAM") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "BEAMPOS") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "DEFAULTS") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "DELTARAY") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "EMFCUT") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "END") {
      continue;
    }
    else if (to_upper(token) == "FREE") {
      free = true;
    }
    else if (to_upper(token) == "FIXED") {
      free = false;
    }
    else if (to_upper(token) == "GEOBEGIN") {
      std::string geoline;
      std::getline(input, geoline);
    }
    else if (to_upper(token) == "GEOEND") {
    }
    else if (to_upper(token) == "MATERIAL") {

    }
    else if (to_upper(token) == "PAIRBREM") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "PART-THR") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "PHOTONUC") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "PHYSICS") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "RANDOMIZ") {
    }
    else if (to_upper(token) == "ROT-DEFI") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
      fFileInfo.nTransform++;
    }
    else if (to_upper(token) == "START") {
    }
    else if (to_upper(token) == "STOP") {
    }
    else if (to_upper(token) == "STEPSIZE") {
      auto c = Card();
      c.Parse(line, input, free);
      fCards.emplace_back(c);
    }
    else if (to_upper(token) == "TITLE") {
      std::getline(input, title);
    }
    else if (to_upper(token) == "USRBIN") {
    }
    else if (token == "RCC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nRCC++;
    }
    else if (token == "XCC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nXCC++;
    }
    else if (token == "YCC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nYCC++;
    }
    else if (token == "ZCC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nYCC++;
    }
    else if (token == "REC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nREC++;
    }
    else if (token == "XEC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nXEC++;
    }
    else if (token == "YEC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nYEC++;
    }
    else if (token == "ZEC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nZEC++;
    }
    else if (token == "RPP") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nRPP++;
    }
    else if (token == "TRC") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nTRC++;
    }
    else if (token == "PLA") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nPLA++;
    }
    else if (token == "XYP") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nXYP++;
    }
    else if (token == "XZP") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nXZP++;
    }
    else if (token == "YZP") {
      auto b = Body();
      b.Parse(line, input, free, high_precision);
      b.transform = fTransform;
      fBodies.emplace_back(b);
      fBodyMap[b.name] = b;
      fFileInfo.nYZP++;
    }
    else if (token == "$start_transform") {
      fTransform = split(line,' ')[1];
    }
    else if (token == "$end_transform") {
      fTransform = "";
    }
    else { // Must be a region
      auto r = Region();
      r.Parse(line, input, free);
      fRegions.emplace_back(r);
      fRegionMap[r.name] = r;
      fFileInfo.nRegions++;
    }
    // std::cout << keyword << " " << token << std::endl;
  }

  fFileInfo.nCards = fCards.size();
  fFileInfo.nBodies = fBodies.size();

}

const std::vector<G4FLUKALoader::Card>& G4FLUKALoader::Cards() const
{
  return fCards;
}

const std::vector<G4FLUKALoader::Body>& G4FLUKALoader::Bodies() const {
  return fBodies;
}

const std::vector<G4FLUKALoader::Region>& G4FLUKALoader::Regions() const
{
  return fRegions;
}

const G4FLUKALoader::FileInfo& G4FLUKALoader::GetFileInfo() const
{
  return fFileInfo;
}

std::map<G4String, G4FLUKALoader::Body> G4FLUKALoader::GetBodyMap() {
  return fBodyMap;
}

std::map<G4String, std::vector<G4FLUKALoader::Rot_defi>> G4FLUKALoader::GetRot_defiMap() {
  return fRotdefiMap;
}

std::map<G4String, G4FLUKALoader::Region> G4FLUKALoader::GetRegionMap() {
  return fRegionMap;
}

G4FLUKALoader::Body G4FLUKALoader::GetBody(const G4String& name)
{
  if(fBodyMap.find(name) != fBodyMap.end()) {
    return fBodyMap[name];
  }
  else {
    throw std::out_of_range(name  + " not found in fBodyMap");
  }
}

std::vector<G4FLUKALoader::Rot_defi> G4FLUKALoader::GetRot_defi(const G4String &name)
{
  if (fRotdefiMap.find(name) != fRotdefiMap.end()) {
    return fRotdefiMap[name];
  }
  else {
    throw std::out_of_range(+ " not found in fRotdefiMap");
  }
}

G4FLUKALoader::Region G4FLUKALoader::GetRegion(const G4String& name) {
  if (fRegionMap.find(name) != fRegionMap.end()) {
    return fRegionMap[name];
  }
  else {
    throw std::out_of_range(+ " not found in fRegionMap");
  }
}

G4HalfSpaceSolid* G4FLUKALoader::GetSolid(const G4String& name) {
  if (fSolidMap.find(name) != fSolidMap.end()) {
    return fSolidMap[name];
  }
  return nullptr;
}

G4PVPlacement* G4FLUKALoader::GetPVPlacement(const G4String& name) {
  G4PVPlacement* pl; // TODO construct
  return pl;
}

void G4FLUKALoader::Construct() {
  ConstructTransformations();
  ConstructBodies();
  ConstructRegions();
}

void G4FLUKALoader::ConstructTransformations() {

  // build rotdefi map
  for (auto card : fCards) {                       // Loop over cards
    if (to_upper(card.keyword) == "ROT-DEFI") {    // select only rot-defi cards
      auto t = Rot_defi();                            // create object
      t.fromCard(card);                               // populate from card
      if (fRotdefiMap.find(t.name) == fRotdefiMap.end()) {
        fRotdefiMap[t.name] = std::vector<Rot_defi>();
      }
      fRotdefiMap[t.name].emplace_back(t);
    }
  }

  // build transformation map
  G4RotationMatrix rotation;
  G4ThreeVector translation;
  for (auto rm : fRotdefiMap) {
    for (auto it = rm.second.begin(); it != rm.second.end(); ++it) {
      (*it).toGeant4RotationAndTranslation(rotation, translation);
    }
    fTransformMap[rm.first] = new G4AffineTransform(rotation, translation);
  }

}

void G4FLUKALoader::ConstructBodies() {

  // loop over cards and construct objects
  for (const auto& body : fBodies) {
    if      (body.keyword == "ARB") {
    }
    else if (body.keyword == "BOX") {
    }
    else if (body.keyword == "RPP") {
      auto xmin = body.params[0]*10;
      auto xmax = body.params[1]*10;
      auto ymin = body.params[2]*10;
      auto ymax = body.params[3]*10;
      auto zmin = body.params[4]*10;
      auto zmax = body.params[5]*10;
      auto solid = new G4HalfSpaceRBox(G4ThreeVector((xmax-xmin)/2, (ymax-ymin)/2, (zmax-zmin)/2),
                                         G4ThreeVector((xmax+xmin)/2, (ymax+ymin)/2, (zmax+zmin)/2),
                                         G4ThreeVector(0,0,0));
      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "RAW") {
    }
    else if (body.keyword == "WED") {
    }
    else if (body.keyword == "SPH") {
    }
    else if (body.keyword == "ELL") {
    }
    else if (body.keyword == "TRC") {
      auto vx = body.params[0]*10;
      auto vy = body.params[1]*10;
      auto vz = body.params[2]*10;
      auto hx = body.params[3]*10;
      auto hy = body.params[4]*10;
      auto hz = body.params[5]*10;
      auto r1 = body.params[6]*10;
      auto r2 = body.params[7]*10;

      auto solid = new G4HalfSpaceCircularCone(G4ThreeVector(vx,vy,vz),
                                               G4ThreeVector(hx,hy,hz),
                                               r1,r2);
      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;

    }
    else if (body.keyword == "RCC") {
      auto vx = body.params[0]*10;
      auto vy = body.params[1]*10;
      auto vz = body.params[2]*10;
      auto hx = body.params[3]*10;
      auto hy = body.params[4]*10;
      auto hz = body.params[5]*10;
      auto r = body.params[6]*10;

      auto solid = new G4HalfSpaceCircularCylinder(G4ThreeVector(vx,vy,vz),
                                                   G4ThreeVector(hx,hy,hz),
                                                   r);
      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "REC") {
      auto vx = body.params[0]*10;
      auto vy = body.params[1]*10;
      auto vz = body.params[2]*10;

      auto hx = body.params[3]*10;
      auto hy = body.params[4]*10;
      auto hz = body.params[5]*10;

      auto r1x = body.params[6]*10;
      auto r1y = body.params[7]*10;
      auto r1z = body.params[8]*10;

      auto r2x = body.params[9]*10;
      auto r2y = body.params[10]*10;
      auto r2z = body.params[11]*10;

      auto solid = new G4HalfSpaceEllipticCylinder(G4ThreeVector(vx,vy,vz),
                                                   G4ThreeVector(hx,hy,hz),
                                                   G4ThreeVector(r1x,r1y,r1z),
                                                   G4ThreeVector(r2x,r2y,r2z));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "XCC") {
      auto ay = body.params[0]*10;
      auto az = body.params[1]*10;
      auto r = body.params[2]*10;

      auto solid = new G4HalfSpaceCircularCylinder(G4ThreeVector(-5e5/2,ay,az),
                                                   G4ThreeVector(5e5,0,0),
                                                   r);
      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "YCC") {
      auto ax = body.params[0]*10;
      auto az = body.params[1]*10;
      auto r = body.params[2]*10;

      auto solid = new G4HalfSpaceCircularCylinder(G4ThreeVector(ax,-5e5/2,az),
                                                   G4ThreeVector(0,05e5,0),
                                                   r);
      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "ZCC") {
      auto ax = body.params[0]*10;
      auto ay = body.params[1]*10;
      auto r = body.params[2]*10;

      auto solid = new G4HalfSpaceCircularCylinder(G4ThreeVector(ax,ay,-5e5/2),
                                                   G4ThreeVector(0,0,5e5),
                                                   r);
      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "XEC") {
      auto ay = body.params[0]*10;
      auto az = body.params[1]*10;
      auto ly = body.params[2]*10;
      auto lz = body.params[3]*10;

      auto solid = new G4HalfSpaceEllipticCylinder(G4ThreeVector(-5e5/2,ay,az),
                                                     G4ThreeVector(5e5,0,0),
                                                     G4ThreeVector(0,ly,0),
                                                     G4ThreeVector(0, 0,lz));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "YEC") {
      auto ax = body.params[0]*10;
      auto az = body.params[1]*10;
      auto lx = body.params[2]*10;
      auto lz = body.params[3]*10;

      auto solid = new G4HalfSpaceEllipticCylinder(G4ThreeVector(ax,-5e5/2,az),
                                                     G4ThreeVector(0,5e5,0),
                                                     G4ThreeVector(lx,0,0),
                                                     G4ThreeVector(0, 0,lz));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "ZEC") {
      auto ax = body.params[0]*10;
      auto ay = body.params[1]*10;
      auto lx = body.params[2]*10;
      auto ly = body.params[3]*10;

      auto solid = new G4HalfSpaceEllipticCylinder(G4ThreeVector(ax,ay,-5e5),
                                                     G4ThreeVector(0,0,5e5),
                                                     G4ThreeVector(lx,0,0),
                                                     G4ThreeVector(0, ly,0));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "PLA") {
      auto hx = body.params[0];
      auto hy = body.params[1];
      auto hz = body.params[2];

      auto vx = body.params[3]*10;
      auto vy = body.params[4]*10;
      auto vz = body.params[5]*10;

      auto solid = new G4HalfSpacePlane(G4ThreeVector(hx,hy,hz),
                                        G4ThreeVector(vx,vy,vz));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "XYP") {
      G4cout << body.name << G4endl;
      auto vz = body.params[0]*10;

      auto solid = new G4HalfSpacePlane(G4ThreeVector(0,0,1),
                                        G4ThreeVector(0,0,vz));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "XZP") {
      auto vy = body.params[0]*10;

      auto solid = new G4HalfSpacePlane(G4ThreeVector(0,1,0),
                                        G4ThreeVector(0,vy,0));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "YZP") {
      auto vx = body.params[0]*10;

      auto solid = new G4HalfSpacePlane(G4ThreeVector(0,1,0),
                                        G4ThreeVector(vx,0,0));

      if (body.transform != "") {
        solid->Rotate(fTransformMap[body.transform]->NetRotation());
        solid->Translate(fTransformMap[body.transform]->NetTranslation());
      }
      fSurfaceMap[body.name] = solid;
    }
    else if (body.keyword == "QUA") {
    }
  }
}

void G4FLUKALoader::ConstructRegions() {
  for (const auto& region : fRegions) {
    auto s = new G4HalfSpaceSolid();
    for (const auto& zone : region.zones) {
      auto z = new G4HalfSpaceZone();
      for (const auto& sao : zone.opAndBodies) {
        G4cout << sao.first << " " << sao.second << " " << fSurfaceMap[sao.second] << G4endl;;
        if (sao.first == operation::inside) {
          z->AddIntersection(fSurfaceMap[sao.second]);
        }
        else if (sao.first == operation::outside) {
          z->AddSubtraction(fSurfaceMap[sao.second]);
        }
      }
      s->AddZone(z);
    }
    fSolidMap[region.name] = s;
  }
}

inline bool G4FLUKALoader::isAllowedCard(std::string card) const {
  std::transform(card.begin(), card.end(), card.begin(),
                 [](unsigned char c) { return std::toupper(c); });
  return fluka_keywords.count(card) > 0 || body_keywords.count(card) > 0;
}