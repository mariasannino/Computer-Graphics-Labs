#include "emissive.h"

#include <iostream>

Emissive::Emissive()
{ }

Emissive::Emissive(Vector3D Ke_, Vector3D rho_d_):
Ke(Ke_), rho_d(rho_d_){}

Vector3D Emissive::getReflectance(const Vector3D& n, const Vector3D& wo,
    const Vector3D& wi) const {
    return  rho_d/3.1416;
};



Vector3D Emissive::getEmissiveRadiance() const
{
    return Ke;
}


Vector3D Emissive::getDiffuseReflectance() const
{
    return rho_d;
}
