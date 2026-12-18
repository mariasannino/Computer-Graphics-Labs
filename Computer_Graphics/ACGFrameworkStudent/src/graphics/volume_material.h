#pragma once //task 1

#include "material.h"
// Include VDB library headers for volume data loading
#include "../../libraries/easyVDB/src/openvdbReader.h"
#include "../../libraries/easyVDB/src/grid.h"
#include "../../libraries/easyVDB/src/bbox.h"





class VolumeMaterial : public Material {
public:
    // Volume rendering parameters
    
    // Lab 1 Task 1: Basic absorption parameters
    float absorption; // Absorption coefficient μₐ - controls how much light is absorbed per unit distance
    glm::vec3 background;  // Background color B - color behind the volume
    glm::vec3 emission_color;  // Lab 1 Task 3: Emitted color Lₑ - radiance that volume emits itself
    
    // Lab 1 Task 2: Ray marching parameters
    float step_length; // Step size Δt for ray marching increments marching increment de t.
    int volume_type;  // 0 = homogeneous (constant density), 1 = heterogeneous (varying density)
    int shader_type;  // 0 = absorption only, 1 = emission-absorption, 2 = full scattering
    float noise_scale; // Controls frequency of 3D noise for heterogeneous volumes
    float noise_detail; // Controls complexity (octaves) of 3D noise
    
    // Lab 2 Task 1: Volume data source
    int volume_source = 0; // 0 = Constant density, 1 = 3D Noise, 2 = VDB File
    
    // Lab 2 Task 2: Scattering parameters
        float scattering_coeff; // μₛ - scattering coefficient (how much light is scattered)
        float extinction_coeff; // μₜ - extinction coefficient (μₐ + μₛ - total light loss)
        int light_steps; // Number of steps for light ray marching
    
    // Lab 2 Task 3: Phase function parameter
    float phase_g; // Henyey-Greenstein asymmetry factor:
    // g=0 isotropic, g>0 forward scattering, g<0 backward scattering
    
    VolumeMaterial(); // Constructor
    
    // Core material methods
    void setUniforms(Camera* camera, glm::mat4 model); // Send uniforms to shader
    void render(Mesh* mesh, glm::mat4 model, Camera* camera); // Render volume
    void renderInMenu(); // Render GUI controls
    
    // Lab 2 Task 1: VDB loading functions
       void loadVDB(std::string file_path); // Load VDB volume file
       void estimate3DTexture(easyVDB::OpenVDBReader* vdbReader); // Convert VDB to 3D texture
    
private:
    Texture* texture = nullptr; // 3D texture for volume data (VDB or noise)

};
