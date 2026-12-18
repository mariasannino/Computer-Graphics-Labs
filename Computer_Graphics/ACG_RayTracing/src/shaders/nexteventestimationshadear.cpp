#include "nexteventestimationshader.h"
#include "../core/utils.h"
#include "../core/hemisphericalsampler.h"
#include "../lightsources/arealightsource.h"

//implementation for task 3.2 only the part of phong then introducing mirrors and transmissive materials 3.3
const double EPSILON = 0.001;
const int MAX_RAY_DEPTH = 4;

NextEventEstimationShader::NextEventEstimationShader(Vector3D bgColor, int numSamples) :
    Shader(bgColor), numSamples(numSamples)
{ }

// Algorithm 3 from annex: This handles multiple samples per pixel in order to apply pure path tracing algorithm in all our samples. 
Vector3D NextEventEstimationShader::computeColor(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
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

// Algorithm 2 next event estimation compute radiance. 
Vector3D NextEventEstimationShader::computeRadiance(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &lsList) const
{
    Intersection its; // initialize intersection. 
    
    if (Utils::getClosestIntersection(r, objList, its)) //get closest intersection line 2
    {
        const Material& mat = its.shape->getMaterial(); //material of the int
        Vector3D hitPoint = its.itsPoint; //hitting point 
        Vector3D n = its.normal.normalized(); //normal of the hitting point. 
        Vector3D wo = (-r.d).normalized(); //vector to the camera direction. 

        Vector3D Le = Vector3D(0.0); // we initialze le
        if (mat.isEmissive()) {
            Le = mat.getEmissiveRadiance(); // emissive radiance of the object if it is a light line 3. 
        }

        //here we handle mirrors and transmissive materials task 3.3 using our prevoius lab implementation. 
        if (r.depth < MAX_RAY_DEPTH && mat.hasSpecular())
        {
            Vector3D wr = 2.0 * dot(n, wo) * n - wo;
            wr = wr.normalized();
            Ray reflection_ray(hitPoint, wr, r.depth + 1);
            return Le + computeRadiance(reflection_ray, objList, lsList);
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
                return Le + computeRadiance(reflection_ray, objList, lsList);
            } else {
                Vector3D wt = -mu * wo + n_x * (mu * nx_wo - std::sqrt(radicand));
                wt = wt.normalized();
                Ray refraction_ray(hitPoint, wt, r.depth + 1);
                return Le + computeRadiance(refraction_ray, objList, lsList);
            }
        }

        Vector3D Lr = reflectedRadiance(its, wo, r.depth, objList, lsList); //line 4 of the algorithm call refledcted radiance method that is the reflected radiance from the surface. 
        return Le + Lr; 
    }
    else 
    {
        return bgColor;
    }
}
// Algorithm 2: ReflectedRadiance
Vector3D NextEventEstimationShader::reflectedRadiance(const Intersection &its, const Vector3D &wo, int depth,
                                                     const std::vector<Shape*> &objList, 
                                                     const std::vector<LightSource*> &lsList) const
{
    
    Vector3D Ldir = directRadiance(its, wo, objList, lsList); // here we call the method for the direct radiance line 8 
    Vector3D Lind = indirectRadiance(its, wo, depth, objList, lsList); // here we call the method for the indirect randiance line 9 
    return Ldir + Lind; // we sum up direct and indirect radiance 
}

// Algorithm 2: DirectRadiance
Vector3D NextEventEstimationShader::directRadiance(const Intersection &its, const Vector3D &wo,
                                                  const std::vector<Shape*> &objList,
                                                  const std::vector<LightSource*> &lsList) const
{
    Vector3D Ldir = Vector3D(0.0); //we initialize the direct radiance vector 
    
    for (auto light : lsList)  // we sample for all the lights in the list of lights. 
    {
        AreaLightSource* areaLight = dynamic_cast<AreaLightSource*>(light); //we check if it is an area light source. 
        if (!areaLight) continue; // if its not then we take the next light if not we follow with this light. 

        Vector3D lightPos = areaLight->sampleLightPosition(); //the position of the light that is sampled randomly with the method that we generated. 
        Vector3D Le = areaLight->getIntensity();  // the intensiy of the arealigth source line 13. 
        double area = areaLight->getArea(); // the area of the light source
        double pdf = 1.0 / area; // the pdf of the light source line 13.

        Vector3D wi = (lightPos - its.itsPoint).normalized(); // we compute wi that is the direction from the light source to the point. 
        double distance = (lightPos - its.itsPoint).length(); // the distance from the point to the light source. 
        
        Ray shadow_ray(its.itsPoint, wi, 0, EPSILON, distance - EPSILON); // we create the shadow ray from the hit point to the light source.
        bool blocked = Utils::hasIntersection(shadow_ray, objList); // we check if the shadow ray intersects any object before reaching the light source.
        
        if (!blocked /*|| its.shape->getMaterial().hasTransmission()*/) //if the ray is not blocked or the material that touches is transmissive then we compute the direct lighting visibility term
        {
            Vector3D fr = its.shape->getMaterial().getReflectance(its.normal, wi, wo); // we compute the BRDF of the material. line 15
            Vector3D area_normal = areaLight->getNormal(); // normal of the area light source ny line 15
            double cosx = std::max(0.0, dot(its.normal, wi)); // we compute the angle between the normal of the hit point nx and the light direction. line 15
            double cosy = std::max(0.0, dot(area_normal, -wi)); // angle between area light normal and direction to hit point line 15
            double G = (cosx * cosy) / (distance * distance); // geometry term line 15
            
            Ldir += (Le * fr * G) / pdf; // we apply the formula for this sample and sum it to the direct light variable line 15
        }
    }
    
    return Ldir; // line 16. 
}

// Algorithm 2: IndirectRadiance
Vector3D NextEventEstimationShader::indirectRadiance(const Intersection &its, const Vector3D &wo, int depth,
                                                    const std::vector<Shape*> &objList,
                                                    const std::vector<LightSource*> &lsList) const
{
    HemisphericalSampler sampler; // initialize the hemispherical sampler line 19 
    Vector3D wi = sampler.getSample(its.normal); // we compute the direction towards the light from point 19
    double pdf = 1.0 / (2.0 * M_PI); //the pdf 19. 

    Ray new_ray(its.itsPoint, wi, depth + 1); // we create a new ray with +1 depth 20
    
    Vector3D Lind = Vector3D(0.0); //we initialize the indirect light vector 21. 
    
    if (depth + 1 < MAX_RAY_DEPTH) // we iterate over all the depths. 22
    {
        Intersection nextIts; //we create the next intersection 
        if (Utils::getClosestIntersection(new_ray, objList, nextIts)) // we get the closest intersection y line 23. 
        {
            Vector3D next_wo = (-new_ray.d).normalized(); // we compute wo that is the ray in the camera direction 24
            Vector3D reflected = reflectedRadiance(nextIts, next_wo, depth + 1, objList, lsList); //we compute its reflected radiance 24
            
            Vector3D fr = its.shape->getMaterial().getReflectance(its.normal, wi, wo); // the brdf 24. 
            double cos_theta = dot(its.normal, wi); //the angle between the intersection and the light direction. 
            
            Lind = (fr * reflected * cos_theta) / pdf; //apply the formula 24. 
        }
    }
    
    return Lind; //return the indirect light 26.
}