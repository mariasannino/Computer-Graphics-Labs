#ifndef TRANSMISSIVE_H
#define TRANSMISSIVE_H

#include "material.h"

class Transmissive : public Material
{
public:
    Transmissive();
    Transmissive(double ior); // Index of refraction

    Vector3D getReflectance(const Vector3D& n, const Vector3D& wo,
                            const Vector3D& wi) const override;

    bool hasSpecular() const override;
    bool hasTransmission() const override;
    bool hasDiffuseOrGlossy() const override;
    bool isEmissive() const override;

    double getIndexOfRefraction() const override;
    Vector3D getEmissiveRadiance() const override;
    Vector3D getDiffuseReflectance() const override;

private:
    double indexOfRefraction; 
};

#endif // TRANSMISSIVE_H