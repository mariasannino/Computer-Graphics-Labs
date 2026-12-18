
#include "areadirectilluminationshader.h"
#include "../core/utils.h"
#include <cmath>

//implementation of task 2.2
const double EPSILON = 0.001;// we increase a bit.
const int MAX_RAY_DEPTH = 5; //to have the maximum number of bounces

AreaDirectIlluminationShader::AreaDirectIlluminationShader(Vector3D bgColor, int numSamples) :
    Shader(bgColor), numSamples(numSamples)
{ }

//IMPLEMENTATION FOR TASK 2.1
Vector3D AreaDirectIlluminationShader::computeColor(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
{
    Intersection its;
    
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
        Vector3D wo = (-r.d).normalized(); //direction from the surface to the camera. 

        // we will add the mirrors and transmissive materials from the previous class
        
        // 1. MIRROR REFLECTION
        if (r.depth < MAX_RAY_DEPTH && mat.hasSpecular())
        {
            Vector3D wr = 2.0 * dot(n, wo) * n - wo;// the reflected direction that is the direcetion where the light is reflected. 
            wr = wr.normalized();
            Ray reflection_ray(hitPoint + n * EPSILON, wr, r.depth + 1); //we crearte the ray from the hit point in the direction of the reflected ray.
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
                Ray refraction_ray(hitPoint , wt, r.depth + 1); // we create the refraction ray
                return computeColor(refraction_ray, objList, lsList);
            }
        }

        //now we start with the change and we will compute the direct illumination from the area light source.
        Vector3D Ldir = Vector3D(0.0); //we create the variable to accumulate the direct lighting.

        for (LightSource* light : lsList) // what we do instead of looping through the number of samples is to loop through the light sources in the scene. 
        {
            AreaLightSource* areaLight = dynamic_cast<AreaLightSource*>(light); // we are checking if the light is an areaLight source.

            if (!areaLight){
                continue; // if the light source is not an area light source we skip 
            }

            for (int j = 0; j < numSamples; j++) //now we will create a loop according to the number of samples. 
            {
                Vector3D lightPos = areaLight->sampleLightPosition(); // we sample a position on the area light source that is 
                Vector3D wi = (lightPos - hitPoint).normalized(); // direction from the hit point to the light source.
                 double distance = (lightPos - hitPoint).length(); // distance squared from hit point to light source.
                Ray shadow_ray(hitPoint , wi, 0, EPSILON, distance-EPSILON); // we create the shadow ray from the hit point to the light source.
                bool blocked = Utils::hasIntersection(shadow_ray, objList);// we check if the shadow ray intersects any object before reaching the light source.
                
                if(!blocked){
                    Vector3D L_i_dir = areaLight->getIntensity(); // we get the intensity of the area light source.
                    Vector3D fr = mat.getReflectance(n, wi, wo); // and now in order to apply the formula we compute the BRDF of the material. 
                    Vector3D area_normal = areaLight->getNormal(); //normal of the area light source ny
                    double cosx = std::max(0.0,dot(n, wi)) ; // we compute the angle between the normal of the hit point nx and the light direction.
                    double cosy = std::max(0.0, dot(area_normal, -wi)); // angle between area light normal and direction to hit point
                   
                    double area = areaLight->getArea(); // area of the area light source
                    double G = (cosx*cosy)/(distance*distance) ; // geometry term
                    double pdf = 1.0 / area;
                    Ldir += (L_i_dir * fr * G) / pdf; // we apply the formula for this sample and summ it to the direct light variable that we initialize before.
                    }
            }
        }
        //in here as the instructions of the lab says we add an ambient term that acts as the indirect lighting. 
        Vector3D ambient(0.3, 0.3, 0.3); 
        Vector3D rho_d = mat.getDiffuseReflectance();
        Vector3D Lindir = ambient * rho_d;
        int lightsamples = lsList.size() * numSamples; // total number of samples from all area light sources
        Vector3D Li = Lindir + (Ldir / lightsamples); // finally we sum the direct normalized and the indirect lighting.
        return Li; //and we obtain the color at the intersection point.
    }
    else 
    {
        return bgColor; // if there is no intersection we return the background color as always. 
    }
}
