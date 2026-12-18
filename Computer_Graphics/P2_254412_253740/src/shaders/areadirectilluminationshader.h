#ifndef AREADIRECTILLUMINATIONSHADER_H
#define AREADIRECTILLUMINATIONSHADER_H

#include "shader.h"

class AreaDirectIlluminationShader : public Shader
{
public:
    AreaDirectIlluminationShader(Vector3D bgColor_, int numSamples_);
    
    virtual Vector3D computeColor(const Ray &r,
                             const std::vector<Shape*> &objList,
                             const std::vector<LightSource*> &lsList) const;
private: 
    Vector3D bgColor;
    int numSamples;
};

#endif // AREADIRECTILLUMINATIONSHADER_H