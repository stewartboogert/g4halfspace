#pragma once

#include "G4ThreeVector.hh"
#include "G4RotationMatrix.hh"
#include "G4AffineTransform.hh"

class G4HalfSpaceTransformation {
public:
  G4HalfSpaceTransformation() = default;

  G4HalfSpaceTransformation(const G4ThreeVector &t,
                            const G4ThreeVector &r) : _t(t), _r(r) {
  }

  G4HalfSpaceTransformation(const G4ThreeVector xp,
                            const G4ThreeVector yp,
                            const G4ThreeVector zp) {

    G4RotationMatrix rmatrix;
    rmatrix.setRows(xp,yp,zp);
    rmatrix = rmatrix.inverse();

    auto a_11 = rmatrix.xx();
    auto a_12 = rmatrix.xy();
    auto a_13 = rmatrix.xz();

    auto a_21 = rmatrix.yx();
    auto a_22 = rmatrix.yy();
    auto a_23 = rmatrix.yz();

    auto a_31 = rmatrix.zx();
    auto a_32 = rmatrix.zy();
    auto a_33 = rmatrix.zz();

    if( fabs(a_31-1) < 1e-9 && a_31 > 1.0)
      a_31 = 1.0;
    else if( fabs(a_31+1) < 1e-9 && a_31 < -1.0)
      a_31 = -1.0;

    double x = 0;
    double y = 0;
    double z = 0;

    if( fabs(a_31) != 1) {
      x = atan2(a_32, a_33);
      y = asin(-a_31);
      z = atan2(a_21, a_11);
    }
    else if(a_31 == -1) {
      z = 0.0;
      x = atan2(a_21, a_11) + z;
      y = M_PI/2.0;
    }
    else if(a_31 == 1) {
      z = 0.0;
      x = atan2(-a_12, -a_13) - z;
      y = -M_PI/2.0;
    }

    _r.set(x,y,z);

  }

  G4HalfSpaceTransformation(const G4ThreeVector &v) {

    G4RotationMatrix rmatrix;

    auto vnorm = v / v.mag();
    G4ThreeVector zaxis = G4ThreeVector(0, 0, 1);
    G4ThreeVector raxis = zaxis.cross(vnorm);
    G4double angle = acos(zaxis.dot(vnorm));

    if (angle == 0) {
      raxis = G4ThreeVector(0, 0, 1);
    }
    rmatrix.set(raxis, angle);
    rmatrix.rectify();

    auto a_11 = rmatrix.xx();
    auto a_12 = rmatrix.xy();
    auto a_13 = rmatrix.xz();

    auto a_21 = rmatrix.yx();
    auto a_22 = rmatrix.yy();
    auto a_23 = rmatrix.yz();

    auto a_31 = rmatrix.zx();
    auto a_32 = rmatrix.zy();
    auto a_33 = rmatrix.zz();

    if( fabs(a_31-1) < 1e-9 && a_31 > 1.0)
      a_31 = 1.0;
    else if( fabs(a_31+1) < 1e-9 && a_31 < -1.0)
      a_31 = -1.0;

    double x = 0;
    double y = 0;
    double z = 0;

    if( fabs(a_31) != 1) {
      x = atan2(a_32, a_33);
      y = asin(-a_31);
      z = atan2(a_21, a_11);
    }
    else if(a_31 == -1) {
      z = 0.0;
      x = atan2(a_12, a_13) + z;
      y = M_PI/2.0;
    }
    else if(a_31 == 1) {
      z = 0.0;
      x = atan2(-a_12, -a_13) - z;
      y = -M_PI/2.0;
    }

    _r.set(x,y,z);
  }

  G4HalfSpaceTransformation(const G4AffineTransform &a) {
    auto rmat = a.NetRotation();
    _r = G4ThreeVector(rmat.thetaX(), rmat.thetaY(), rmat.thetaZ());
    _t = a.NetTranslation();
  }

  G4RotationMatrix GetRotationMatrix() {
    G4RotationMatrix rmat;
    rmat.rotateX(_r.x());
    rmat.rotateY(_r.y());
    rmat.rotateZ(_r.z());
    rmat.rectify();
    return rmat;
  }

  G4ThreeVector GetRotation() {
    return _r;
  }

  G4ThreeVector GetTranslation() {
    return _t;
  }

  G4ThreeVector GetScale() {
    return _s;
  }

  void SetRotation(G4ThreeVector &rot) {
    _r = rot;
  }

  void SetTranslation(G4ThreeVector &trans) {
    _t = trans;
  }

  void SetScale(G4ThreeVector scale) {
    _s = scale;
  }

  G4AffineTransform GetAffineTransform() {
    auto rmat = GetRotationMatrix();
    return G4AffineTransform(rmat, _t);
  }

  void GetAxisAngle(G4ThreeVector &axis, double &delta) {
    G4RotationMatrix rmat;
    rmat.rotateX(_r.x());
    rmat.rotateY(_r.y());
    rmat.rotateZ(_r.z());
    rmat.rectify();
    rmat.getAngleAxis(delta, axis);
  }

  std::string ToString() {
    std::stringstream ss;
    ss << _t << " " << _r << " " << _s;

    return ss.str();
  }

private:
  G4ThreeVector _t = G4ThreeVector(0,0,0); // translation
  G4ThreeVector _r = G4ThreeVector(0,0,0); // rotation
  G4ThreeVector _s = G4ThreeVector(1,1,1); // scale
};