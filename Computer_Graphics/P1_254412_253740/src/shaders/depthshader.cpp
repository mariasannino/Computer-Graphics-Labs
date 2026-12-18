#include "depthshader.h"

#include "../core/utils.h"

DepthShader::DepthShader() :
    color(Vector3D(1, 0, 0))
{ }

DepthShader::DepthShader(Vector3D hitColor_, double maxDist_, Vector3D bgColor_) :
    Shader(bgColor_), maxDist(maxDist_), color(hitColor_)
{ }

Vector3D DepthShader::computeColor(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
{
    Intersection its;
    if(Utils::getClosestIntersection(r, objList, its))
    {
        Vector3D origin = r.o;
        Vector3D hitPoint = its.itsPoint;

        float dist = (hitPoint - origin).length();
        float dist_normalized = dist / maxDist;
        float color_intensity = std::max(1.0 - dist_normalized, 0.0);

        return Vector3D(0.0, color_intensity, 0.0) ; //the color intensity that is applied by the distance of the object applied on the green channel.
    }
    return bgColor;
}
