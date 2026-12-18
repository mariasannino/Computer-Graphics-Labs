#include "transmissive.h"
#include <iostream>
#include <cmath>

Transmissive::Transmissive() : indexOfRefraction(1.5) { } // Default: glass

Transmissive::Transmissive(double ior) : indexOfRefraction(ior) { }

Vector3D Transmissive::getReflectance(const Vector3D& n, const Vector3D& wo,
                                      const Vector3D& wi) const {
   
    return Vector3D(0.0, 0.0, 0.0);
}

bool Transmissive::hasSpecular() const { 
    return false; 
}

bool Transmissive::hasTransmission() const { 
    return true; //it has transmission
}

bool Transmissive::hasDiffuseOrGlossy() const { 
    return false; 
}

bool Transmissive::isEmissive() const { 
    return false; 
}

double Transmissive::getIndexOfRefraction() const {
    return indexOfRefraction;
}

Vector3D Transmissive::getEmissiveRadiance() const {
    return Vector3D(0.0, 0.0, 0.0);
}

Vector3D Transmissive::getDiffuseReflectance() const {
    return Vector3D(0.0, 0.0, 0.0); 
}