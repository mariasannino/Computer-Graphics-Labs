#include "phong.h"
#include <iostream>

Phong::Phong()
{ }

Phong::Phong(Vector3D Kd_, Vector3D Ks_, float alpha_):
rho_d(Kd_), Ks(Ks_), alpha(alpha_){}


Vector3D Phong::getReflectance(const Vector3D& n, const Vector3D& wo,
    const Vector3D& wi) const { 
    //Implementation of task 1 

    // We work always with normalized vectors so we normalize them first. 
    Vector3D normal = n.normalized(); // normal vector at the intersection point
    Vector3D wo_norm = wo.normalized(); // outgoing direction towards the camera
    Vector3D wi_norm = wi.normalized(); // incoming light direction

    //we will always avoid negative values with max(0, ...) because negative values do not make sense in this context as they would represent light coming from behind the surface.
    
    // Diffuse component
    Vector3D diffuse = rho_d / M_PI; // Diffuse BRDF component: p_d/pi
    
    // Specular component 
    Vector3D wr = 2.0 * dot(normal, wi_norm) * normal - wi_norm; // Reflected direction: w_r = 2(N·w_i)N - w_i
    wr = wr.normalized();
    
    float cos_alpha = std::max(0.0f, (float)dot(wo_norm, wr)); // Angle between view direction and reflected direction
    
    
    Vector3D specular = Ks * std::pow(cos_alpha, alpha); // Specular BRDF component
    specular = specular * ((alpha + 2.0f) / (2.0f * M_PI)); //we add the new term (α + 2)/(2π) TASK 1.

    // Combine components
    Vector3D fr = diffuse + specular; // Total BRDF: that is the sum of diffuse and specular components.
    return fr;
};




Vector3D Phong::getDiffuseReflectance() const
{
    return rho_d;
}