#include "normalshader.h"
#include "../core/utils.h"

NormalShader::NormalShader() :
    color(Vector3D(1, 0, 0)) 
{ }

NormalShader::NormalShader(Vector3D hitColor_, double dummy_, Vector3D bgColor_) :
    Shader(bgColor_), color(hitColor_)
{ }

Vector3D NormalShader::computeColor(const Ray &r,
                                    const std::vector<Shape*> &objList,
                                    const std::vector<LightSource*> &lsList) const
{
    Intersection its;
    if(Utils::getClosestIntersection(r, objList, its))
    {
        Vector3D normal = its.normal; // normal vector at the  intersection
        return (normal + Vector3D(1.0,1.0,1.0)) * 0.5; // after computing the normal vector apply the formula from the lab to convert it to RGB.
    }
    return bgColor; //if there is no intersection returns background color that is black. 
}


