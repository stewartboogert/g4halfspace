#pragma once

#include "G4ThreeVector.hh"
#include "G4VHalfSpace.hh"

class G4HalfSpaceZone;

class G4HalfSpaceXZPlane : public G4VHalfSpace {
public:
  G4HalfSpaceXZPlane();
  G4HalfSpaceXZPlane(G4double y);
  ~G4HalfSpaceXZPlane();

  virtual G4double ImplicitFunction(const G4ThreeVector&p) const override;
  std::vector<G4ThreeVector> Intersection(const G4ThreeVector& p, const G4ThreeVector& v) const override;

  virtual void Translate(const G4ThreeVector& t) override;
  virtual void Rotate(const G4RotationMatrix& r) override;
  virtual void Transform(const G4AffineTransform& a) override;

  virtual G4SurfaceMeshCGAL* GetSurfaceMesh()  override;

protected:
  G4double _y =  0.0;
};