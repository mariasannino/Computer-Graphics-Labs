#include "hemisphericaldirectilluminationshader.h"
#include "../core/utils.h"
#include "../core/hemisphericalsampler.h"


const double EPSILON = 0.001;// we increase a bit.
const int MAX_RAY_DEPTH = 5; //to have the maximum number of bounces

HemisphericalDirectIlluminationShader::HemisphericalDirectIlluminationShader(Vector3D bgColor, int numSamples) :
    Shader(bgColor), numSamples(numSamples)
{ }

//IMPLEMENTATION FOR TASK 2.1
Vector3D HemisphericalDirectIlluminationShader::computeColor(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
{
    Intersection its; //create an instance of the intersection 
    
    // first we will check the rays that will go from the camara to the light source directly that is when they have 0 bounces.
    if (Utils::getClosestIntersection(r, objList, its)) // if there is an intersection of the ray.
    {
        if (its.shape->getMaterial().isEmissive()) // then we check if the object that we intersect emmits light.
        {
            return its.shape->getMaterial().getEmissiveRadiance(); // and then if its emissive we return the light it emmits. 
        }
        
        const Material& mat = its.shape->getMaterial(); // we get the material of the intersected object.
        Vector3D hitPoint = its.itsPoint; // we get the hit point of the intersection.
        Vector3D n = its.normal.normalized(); // we get the normal at the intersection point 
        Vector3D wo = (-r.d).normalized(); //direction from the surface (point that hits) to the camera. 

        // we will add the mirrors and transmissive materials from the previous lab. 
        
        // 1. MIRROR REFLECTION
        if (r.depth < MAX_RAY_DEPTH && mat.hasSpecular())
        {
            Vector3D wr = 2.0 * dot(n, wo) * n - wo;// the reflected direction that is the direcetion where the light is reflected. 
            wr = wr.normalized();
            Ray reflection_ray(hitPoint , wr, r.depth + 1); //we crearte the ray from the hit point in the direction of the reflected ray.
            return computeColor(reflection_ray, objList, lsList);
        }

        // 2. TRANSMISSION
        if (r.depth < MAX_RAY_DEPTH && mat.hasTransmission())
        {
            double ior = mat.getIndexOfRefraction(); // here from the index of refraction of the material. 
            bool entering = dot(n, wo) > 0; // we compute if the ray is entering or leaving the material by checking the dot product between the normal and the wo vector is positive or negative.
            Vector3D n_x = entering ? n : -n; //then according to the boolean we will define the normal
            double eta1 = entering ? 1.0 : ior; // if entering from air to material or material to air
            double eta2 = entering ? ior : 1.0; // if entering from material to air or air to material
            double mu = eta1 / eta2; //then we compute the refraction ratio
            double nx_wo = dot(n_x, wo); //this is the angle between the normal and the wo vector. 
            double radicand = 1.0 - mu * mu * (1.0 - (nx_wo * nx_wo));

            if (radicand < 0.0) {
                // Total internal reflection that then we will compute as it is a mirror. 
                Vector3D wr = 2.0 * dot(n_x, wo) * n_x - wo;
                wr = wr.normalized();
                Ray reflection_ray(hitPoint , wr, r.depth + 1);
                return computeColor(reflection_ray, objList, lsList);
            } else {
                //if not total internal reflection then it transmits and we apply Snell's law
                Vector3D wt = -mu * wo + n_x * (mu * nx_wo - std::sqrt(radicand)); // refracted direction 
                wt = wt.normalized();
                Ray refraction_ray(hitPoint, wt, r.depth + 1); // we create the refraction ray
                return computeColor(refraction_ray, objList, lsList);
            }
        }

        //now we will compute if the ray bounces one time before hitting the light source that is the maximum bounces for the hemispherical direct illumination shader.
        Vector3D Ldir = Vector3D(0.0); //we create the variable to accumulate the direct lighting.
        HemisphericalSampler sampler; //this gives us points in the hemisphere that is an sphere in half that has the normal as the center. 
        
        for (int j = 0; j < numSamples; j++) //now we will create a loop according to the number of samples. 
        {
            Vector3D wj = sampler.getSample(n); //we compute the sample direction in the hemisphere with the normal n. 
            
            Ray ray_j(hitPoint, wj);// and then we create the ray that goes from the hit point in the direction of the sample.
            ray_j.minT = EPSILON; // in order to not start the ray at the hitting point we initialize t_min to epsilon. 
            Intersection lightIts; //now we will check if the second ray that starts from the hit point intersects any object that emmits light. 
            
            if (Utils::getClosestIntersection(ray_j, objList, lightIts))  // again we check if there is an intersection.
            {
                if (lightIts.shape->getMaterial().isEmissive()) // and if the intersected object emmits light then the emmitted radiance will be diff from 0 so becuase of this we are only interested in lightsources. 
                {
                    Vector3D L_i_dir = lightIts.shape->getMaterial().getEmissiveRadiance(); //and then we get the light it emmits. 
                    Vector3D fr = mat.getReflectance(n, wj, wo); // and now in order to apply the formula we compute the BRDF of the material. 
                    double cos = dot(n, wj); // we compute the angle between the normal and the sample direction.
                    double pdf = 1.0 / (2.0 * M_PI); //the probablylity is equal for all the samples. 
                    Ldir += (L_i_dir * fr * cos) / pdf; // we apply the formula for this sample and summ it to the direct light variable that we initialize before.
                }
            }
        }
        //in here as the instructions of the lab says we add an ambient term that acts as the indirect lighting. 
        Vector3D ambient(0.3, 0.3, 0.3); 
        Vector3D rho_d = mat.getDiffuseReflectance();
        Vector3D Lindir = ambient * rho_d;
        
        Vector3D Li = Lindir + (Ldir / numSamples); // finally we sum the direct normalized and the indirect lighting.
        return Li; //and we obtain the color at the intersection point.
    }
    else 
    {
        return bgColor; // if there is no intersection we return the background color as always. 
    }
}
