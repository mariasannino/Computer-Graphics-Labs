#ifndef NORMALSHADER_H
#define NORMALSHADER_H

#include "shader.h"
#include "../core/vector3d.h"
#include "../core/ray.h"
#include "../core/intersection.h"
#include <vector>

class NormalShader : public Shader
{
public:
    NormalShader();
    NormalShader(Vector3D hitColor_, double dummy_, Vector3D bgColor_); // dummy_ to match DepthShader pattern

    Vector3D computeColor(const Ray &r,
                          const std::vector<Shape*> &objList,
                          const std::vector<LightSource*> &lsList) const;

private:
    Vector3D color;
};

#endif // NORMALSHADER_H