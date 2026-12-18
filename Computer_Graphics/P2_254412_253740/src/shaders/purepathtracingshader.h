#ifndef PUREPATHTRACINGSHADER_H
#define PUREPATHTRACINGSHADER_H

#include "shader.h"

class PurePathTracingShader : public Shader
{
public:
    PurePathTracingShader(Vector3D bgColor, int numSamples);

    Vector3D computeColor(const Ray &r, 
                         const std::vector<Shape*> &objList, 
                         const std::vector<LightSource*> &lsList) const override;

private:
    int numSamples;
    
    Vector3D computeRadiance(const Ray &r, 
                            const std::vector<Shape*> &objList, 
                            const std::vector<LightSource*> &lsList) const;
};

#endif // PUREPATHTRACINGSHADER_H