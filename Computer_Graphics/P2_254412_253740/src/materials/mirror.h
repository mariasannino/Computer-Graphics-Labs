#ifndef MIRROR_H
#define MIRROR_H

#include "material.h"

class Mirror : public Material
{
public:
    Mirror();

    Vector3D getReflectance(const Vector3D& n, const Vector3D& wo,
                            const Vector3D& wi) const override;

    bool hasSpecular() const override;
    bool hasTransmission() const override;
    bool hasDiffuseOrGlossy() const override;
    bool isEmissive() const override;
};

#endif // MIRROR_H