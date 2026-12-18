#ifndef HEMISPHERICALDIRECTILLUMINATIONSHADER_H
#define HEMISPHERICALDIRECTILLUMINATIONSHADER_H

#include "shader.h"

class HemisphericalDirectIlluminationShader : public Shader
{
public:
    HemisphericalDirectIlluminationShader(Vector3D bgColor_, int numSamples_);

    virtual Vector3D computeColor(const Ray &r,
                             const std::vector<Shape*> &objList,
                             const std::vector<LightSource*> &lsList) const;

private: 
    Vector3D bgColor;
    int numSamples;
};

#endif // HEMISPHERICALDIRECTILLUMINATIONSHADER_H