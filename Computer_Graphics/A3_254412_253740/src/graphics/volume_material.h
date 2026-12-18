#pragma once //task 1

#include "material.h"

class VolumeMaterial : public Material {
public:
    //we initialize the volume rendering parameters
    float absorption; //this is the absption coefficient μa that controls how much light is absorbed.
    glm::vec3 background; //this is the background color B that is the color that we have behind the volume.
    glm::vec3 emission_color; // Task 3: this is the emmitted color Le that its the radiance that emmits the volume itself.
    //task 2
    float step_length; //task2: this is the step size that we use for ray marching increment de t.
    int volume_type; // task2: 0 = homogeneous, 1 = heterogeneous
    int shader_type; //task2  0 = absorption task3 1 = emission-absorption
    float noise_scale; // TASK 2: this controls the frequency of 3D noise for hetereogeneous volumes.
    float noise_detail; // TASK 2: this controls the complexity of the 3D noise.
    
    VolumeMaterial();
    ~VolumeMaterial();

    void setUniforms(Camera* camera, glm::mat4 model);
    void render(Mesh* mesh, glm::mat4 model, Camera* camera);
    void renderInMenu();
};
