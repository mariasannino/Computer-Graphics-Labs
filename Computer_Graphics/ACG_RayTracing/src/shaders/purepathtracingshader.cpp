#include "purepathtracingshader.h"
#include "../core/utils.h"
#include "../core/hemisphericalsampler.h"

//Implementation for task 3.1
const double EPSILON = 0.001;
const int MAX_RAY_DEPTH = 4;

PurePathTracingShader::PurePathTracingShader(Vector3D bgColor, int numSamples) :
    Shader(bgColor), numSamples(numSamples)
{ }

// Algorithm 3 from annex: This handles multiple samples per pixel in order to apply pure path tracing algorithm in all our samples. 
Vector3D PurePathTracingShader::computeColor(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
{
    
    if (r.depth == 0) { //first we check if the ray depth is zero in order to only implement the multiple samples algorithm on the first ray. 
        Vector3D finalColor(0.0);// initialize the final color. 
        
        
        for (int i = 0; i < numSamples; i++) { //here we iterate over all the samples. 
            finalColor += computeRadiance(r, objList, lsList); //then we call the compute radiance that is algorithm 1 and we sum the radiance for all the samples. 
        }
        
        return finalColor / numSamples; //then we avg over all the samples.
    }
    else {
        return computeRadiance(r, objList, lsList); // if the ray has not depth zero and form example depth 1 we compute only the radiance of that, not iterating over all samples. 
    }
}

// Algorithm 1: compute radiance 
Vector3D PurePathTracingShader::computeRadiance(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
{
    Intersection its; //create an instance of the intersection. 
    
    
    if (Utils::getClosestIntersection(r, objList, its))  // we get the closest intersection line 2. 
    {
        const Material& mat = its.shape->getMaterial(); //mat of the obj
        Vector3D hitPoint = its.itsPoint; //hit point 
        Vector3D n = its.normal.normalized(); //normal of the hit poitn. 
        Vector3D wo = (-r.d).normalized(); // ray from the hit point to the camera. 

        // Here we put the code for mirrors and transmissive materials from lab 1. 
        if (r.depth < MAX_RAY_DEPTH && mat.hasSpecular())
        {
            Vector3D wr = 2.0 * dot(n, wo) * n - wo;
            wr = wr.normalized();
            Ray reflection_ray(hitPoint, wr, r.depth + 1);
            return computeRadiance(reflection_ray, objList, lsList);
        }

        if (r.depth < MAX_RAY_DEPTH && mat.hasTransmission())
        {
            double ior = mat.getIndexOfRefraction();
            bool entering = dot(n, wo) > 0;
            Vector3D n_x = entering ? n : -n;
            double eta1 = entering ? 1.0 : ior;
            double eta2 = entering ? ior : 1.0;
            double mu = eta1 / eta2;
            double nx_wo = dot(n_x, wo);
            double radicand = 1.0 - mu * mu * (1.0 - (nx_wo * nx_wo));

            if (radicand < 0.0) {
                Vector3D wr = 2.0 * dot(n_x, wo) * n_x - wo;
                wr = wr.normalized();
                Ray reflection_ray(hitPoint, wr, r.depth + 1);
                return computeRadiance(reflection_ray, objList, lsList);
            } else {
                Vector3D wt = -mu * wo + n_x * (mu * nx_wo - std::sqrt(radicand));
                wt = wt.normalized();
                Ray refraction_ray(hitPoint, wt, r.depth + 1);
                return computeRadiance(refraction_ray, objList, lsList);
            }
        }

        //we initialize the emmitted light and if the material that hits is emissive then we return the emissive radiance. line 3. 
        Vector3D Lo = Vector3D(0.0);
        if (mat.isEmissive()) {
            Lo = mat.getEmissiveRadiance(); // direct illumination when it hits directly the light source 
        }

        // now we initialize the sampler hemisphere and compute the vector wi that is in the direction to the light source, and also the pdf of the vector line 4. 
        HemisphericalSampler sampler;
        Vector3D wi = sampler.getSample(n);
        double pdf = 1.0 / (2.0 * M_PI);

        // now we iterate until the max depth line 5. 
        if (r.depth < MAX_RAY_DEPTH) 
        {
            //we create a new ray in the hit point to the light direction with adding a depth. line 6. 
            Ray new_ray(hitPoint, wi, r.depth + 1);
            
            // we compute the emmited radiance of the new ray, the brdf and the angle between the normal and wi. 
            Vector3D Li = computeRadiance(new_ray, objList, lsList); //we call it recursively is the indirect. 
            Vector3D fr = mat.getReflectance(n, wi, wo);
            double cos_theta = dot(n, wi);
            
            Lo += (fr * Li * cos_theta) / pdf; // and then we apply line 7. that it adds through all the depths. line 7
        }
        
     
        return Lo; // we return lo line 9. that is the direct and the indirect light summed up. 
    }
    else 
    {
        return bgColor;
    }
}