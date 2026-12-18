#include "arealightsource.h"

AreaLightSource::AreaLightSource(Square* areaLightsource_) :
    myAreaLightsource(areaLightsource_)
{ }



Vector3D AreaLightSource::getIntensity() const
{
    return myAreaLightsource->getMaterial().getEmissiveRadiance();
}


Vector3D AreaLightSource::sampleLightPosition()   const //task 2.2 
{
    //FILL(...)
    // 
    // Generate random coordinates. 
    double u = (double)rand() / RAND_MAX;  // 0 to 1 because we are normalizing it with the max num of random.
    double v = (double)rand() / RAND_MAX;  
    
    // Sample a point on the square using: corner + u*v1 + v*v2 what is doing is staritng at the corner of the area light and move up and right to the point. 
    return myAreaLightsource->corner + 
           u * myAreaLightsource->v1 + 
           v * myAreaLightsource->v2;
   
}


