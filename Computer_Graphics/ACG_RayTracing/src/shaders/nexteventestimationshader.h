#ifndef NEXTEVENTESTIMATIONSHADER_H
#define NEXTEVENTESTIMATIONSHADER_H

#include "shader.h"

class NextEventEstimationShader : public Shader
{
public:
    NextEventEstimationShader(Vector3D bgColor, int numSamples);

    Vector3D computeColor(const Ray &r, 
                         const std::vector<Shape*> &objList, 
                         const std::vector<LightSource*> &lsList) const override;

private:
    int numSamples;
    
    Vector3D computeRadiance(const Ray &r, 
                            const std::vector<Shape*> &objList, 
                            const std::vector<LightSource*> &lsList) const;
                            
    Vector3D reflectedRadiance(const Intersection &its, const Vector3D &wo, int depth,
                              const std::vector<Shape*> &objList, 
                              const std::vector<LightSource*> &lsList) const;
                              
    Vector3D directRadiance(const Intersection &its, const Vector3D &wo,
                           const std::vector<Shape*> &objList,
                           const std::vector<LightSource*> &lsList) const;
                           
    Vector3D indirectRadiance(const Intersection &its, const Vector3D &wo, int depth,
                             const std::vector<Shape*> &objList,
                             const std::vector<LightSource*> &lsList) const;

   
};

#endif // NEXTEVENTESTIMATIONSHADER_H