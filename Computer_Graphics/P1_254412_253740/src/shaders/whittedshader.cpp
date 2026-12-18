#include "whittedshader.h"
#include <core/utils.h>

const double EPSILON = 0.01;
const int MAX_RAY_DEPTH = 5;

WhittedShader::WhittedShader() : Shader() { }

WhittedShader::WhittedShader(Vector3D bgColor_) : Shader(bgColor_) { }

Vector3D WhittedShader::computeColor(const Ray &r,
                                    const std::vector<Shape*> &objList,
                                    const std::vector<LightSource*> &lsList) const
{
    Intersection its;
    Vector3D Lo(0.0, 0.0, 0.0);

    // Check for closest intersection
    if (!Utils::getClosestIntersection(r, objList, its))
        return bgColor;

    Vector3D hitPoint = its.itsPoint;
    Vector3D n = its.normal.normalized();
    Vector3D wo = (-r.d).normalized();

    const Shape* hitShape = its.shape;
    const Material& mat = hitShape->getMaterial();

    // TASK 5.3: 
    if (r.depth < MAX_RAY_DEPTH && mat.hasSpecular()) // Specular reflection a mirror
    {
        
        Vector3D wr = 2.0 * dot(n, wo) * n - wo; // reflected direction.
        wr = wr.normalized();

        Ray reflection_ray(hitPoint + n * EPSILON, wr, r.depth + 1); // Reflection ray.
        Vector3D reflection_color = computeColor(reflection_ray, objList, lsList);
        
        return reflection_color;
    }

    // TASK 5.4: 
    if (r.depth < MAX_RAY_DEPTH && mat.hasTransmission()) // like a glass or water
    {
        double ior = mat.getIndexOfRefraction(); //  index of refraction of the material
        
        // check if the ray is entering or exiting the material
        bool entering = dot(n, wo) > 0; //true if entering false if exiting
        Vector3D n_x = entering ? n : -n; // normal pointing against the incident ray
        double eta1 = entering ? 1.0 : ior; // from air to material or material to air
        double eta2 = entering ? ior : 1.0; // from material to air or air to material
        double mu = eta1 / eta2; //refraction ratio

        double nx_wo = dot(n_x, wo); //cos(theta_i)
        double radicand = 1.0 - mu * mu * (1.0 - (nx_wo * nx_wo));//what goes inside the square root

        // Check for total internal reflection (radicand < 0)
        if (radicand < 0.0) {
            // Total internal reflection we treat it as a perfect reflection that is a mirror
            Vector3D wr = 2.0 * dot(n_x, wo) * n_x - wo; // ideal reflection direction
            wr = wr.normalized();
            Ray reflection_ray(hitPoint + n_x * EPSILON, wr, r.depth + 1);
            Vector3D reflection_color = computeColor(reflection_ray, objList, lsList);
            return reflection_color;
        } else {
        // Refraction we will compute the refracted ray using the lab formula
            Vector3D wt = -mu * wo + n_x * (mu * nx_wo - std::sqrt(radicand));
            wt = wt.normalized();
            
            Ray refraction_ray(hitPoint - n_x * EPSILON, wt, r.depth + 1);
            Vector3D refraction_color = computeColor(refraction_ray, objList, lsList);
            Lo += refraction_color;
        }
    }

    // TASK 5.2: 
 
    Vector3D a_t(0.3, 0.3, 0.3); // Ambient constant SET TO 0.3 FOR MORE ILLUMINATION WORKS FROM 0.1 TO 0.3
    Vector3D rho_d = mat.getDiffuseReflectance();
    Lo += a_t * rho_d; //this is the ambient term that is equal to a_t * p_d.

    
    for (auto light : lsList) // so we have to loop over all point light sources this is s=1 to nL
    {
        Vector3D lightPos = light->sampleLightPosition(); //it is the position of the light source 
        Vector3D wi = (lightPos - hitPoint).normalized(); // w_i^s - direction from hit point to light source
        double lightDistance = (lightPos - hitPoint).length(); // distance from hit point to light source
       
        // Visibility term V_s(x)
        Ray shadowRay(hitPoint + n * EPSILON, wi, 0, EPSILON, lightDistance - EPSILON); // Shadow ray 
        bool blocked = Utils::hasIntersection(shadowRay, objList); // Check if shadow ray is blocked by any object it is 1 if blocked 0 if not blocked

        if (!blocked) // if not blocked we compute the contribution of this light source to Lo
        {
            
            Vector3D f_r = mat.getReflectance(n, wo, wi); // BRDF what we implemented in Phong
            Vector3D L_i = light->getIntensity(); // L_i^s
            double cosTheta = std::max(0.0, dot(n, wi)); 
            Lo += f_r * L_i * cosTheta; //we add the contribution of this light source to Lo
        }
    }

    return Lo;
}