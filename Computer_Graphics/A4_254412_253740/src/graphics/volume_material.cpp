#include "volume_material.h" //include for volume rendering tasks 1, 2 and 3
#include "application.h"

// Constructor: Initialize all volume rendering parameters with default values
VolumeMaterial::VolumeMaterial() : Material()
{
    // Lab 1 Task 1: Basic rendering parameters
    this->background = glm::vec3(0.53f, 0.81f, 0.92f); //  background
    this->absorption = 2.809f; // Absorption coefficient μₐ - controls how opaque the volume appears
    this->emission_color = glm::vec3(0,0,0); // Initially no emission (black)
    this->step_length = 0.012f; // Lab 1 Task 2: Step size for ray marching
    this->volume_type = 1; // Lab 1 Task 2: 0 = homogeneous (constant density), 1 = heterogeneous (varying density)
    this->shader_type = 1; // Lab 1 Task 2: 0 = absorption only, Lab 1 Task 3: 1 = emission-absorption lab2 task 2: 2 = full emission model
    
    // Lab 1 Task 2: Noise parameters for heterogeneous volumes
    this->noise_scale = 5.0f; // Scale factor for noise frequency
    this->noise_detail = 3.0f; // Number of octaves for noise detail
    this->volume_source = 0;// Lab 2 Task 1: 0 = Constant density as default
   
    // Lab 1 Task 1: Initialize with basic shader (will be changed during render based on shader_type)
    this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/emission_absorption.fs");
    
    // Lab 2 Task 2: Scattering parameters
    this->scattering_coeff = 1.0f; // μₛ - scattering coefficient (how much light is redirected)
    this->light_steps = 16; // Number of steps for secondary ray marching to light source
    
    // Lab 2 Task 3: Phase function parameter
    this->phase_g = 0.0f; // Henyey-Greenstein asymmetry factor: 0 = isotropic scattering
}

// Send all uniform parameters to the currently bound shader
void VolumeMaterial::setUniforms(Camera* camera, glm::mat4 model)
{
    // Lab 1 Task 1 & 2 & 3: Send core rendering data to shader
    this->shader->setUniform("u_viewprojection", camera->viewprojection_matrix); // Camera transform
    this->shader->setUniform("u_camera_position", camera->eye); // Camera world position
    this->shader->setUniform("u_model", model); // Volume model matrix
    
    // Lab 1 Task 1: Basic volume properties
    this->shader->setUniform("u_absorption", this->absorption); // Absorption coefficient μₐ
    this->shader->setUniform("u_background", this->background); // Background color B
    
    // Lab 1 Task 2: Ray marching parameters
    this->shader->setUniform("u_step_length", this->step_length); // Step size Δt between volume samples
    this->shader->setUniform("u_volume_type", this->volume_type); // Volume type (homogeneous/heterogeneous)
    this->shader->setUniform("u_noise_scale", this->noise_scale); // Noise frequency scaling
    this->shader->setUniform("u_noise_detail", this->noise_detail); // Noise detail (octaves)
    
    // Lab 1 Task 3: Emission parameters
    this->shader->setUniform("u_emission_color", this->emission_color); // Emitted color Lₑ
    this->shader->setUniform("u_shader_type", this->shader_type);  // Which shader model to use
    
    // Lab 2 Task 1: Volume data source
    this->shader->setUniform("u_volume_source", this->volume_source);
    if (this->texture) {  // Bind 3D texture if VDB data is loaded
        this->shader->setUniform("u_texture", this->texture, 0);
    }
    // Lab 2 Task 2: Scattering parameters
    this->shader->setUniform("u_scattering_coefficient", this->scattering_coeff);// μₛ
  
    this->shader->setUniform("u_light_steps", this->light_steps);// Light ray marching steps
    // Send light properties to shader (uses first light in list)
    Application::instance->light_list[0]->setUniforms(this->shader, model);
    
    // Lab 2 Task 3: Phase function parameter
    this->shader->setUniform("u_phase_g", this->phase_g); // Henyey-Greenstein asymmetry factor
        

    
}

// Render the volume using appropriate shader based on shader_type
void VolumeMaterial::render(Mesh* mesh, glm::mat4 model, Camera* camera)
{
    if (mesh) {
        // Select shader based on current shader_type
        if (this->shader_type == 0) { // Lab 1 Task 1-2: Absorption only
            this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/volume.fs");
        }
        else if (this->shader_type == 1) { // Lab 1 Task 3: Emission-Absorption
            this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/emission_absorption.fs");
        }
        else if (this->shader_type == 2) { // Lab 2: Full Scattering Model
            this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/full_model.fs");
        }
        // Enable shader, set uniforms, render mesh, disable shader
        if (this->shader) {
                   this->shader->enable();
                   setUniforms(camera, model);
                   mesh->render(GL_TRIANGLES);
                   this->shader->disable();
               }
           }
       }


// Render ImGUI controls for volume parameters
void VolumeMaterial::renderInMenu()
{
    // Shader type selection
    const char* shader_types[] = { "Absorption", "Emission-Absorption", "Full Scattering" };
    ImGui::Combo("Shader Type", &this->shader_type, shader_types, 3);
    
    // Lab 2 Task 1: Volume data source selection
    const char* source_names[] = { "Constant", "3D Noise", "VDB File" };
    ImGui::Combo("Volume Source", &volume_source, source_names, 3);
    
    // Ray marching settings
    ImGui::SliderFloat("Step Length", &this->step_length, 0.004f, 0.1f);
    ImGui::SliderFloat("Absorption", &this->absorption, 0.0f, 5.0f); // How opaque the volume is
    ImGui::ColorEdit3("Volume Color", (float*)&this->emission_color); // Emission color control
    
    //  scattering controls (Lab 2 - Task 2 and 3)
    if (this->shader_type == 2) { // Only show for Full Scattering shader
        ImGui::SliderFloat("Scattering Coefficient", &this->scattering_coeff, 0.0f, 3.0f);
        ImGui::SliderInt("Light Steps", &this->light_steps, 4, 32); // Light ray quality
        
        // LAB 2  TASK 3: Phase function controls
        ImGui::SliderFloat("Phase Anisotropy (g)", &this->phase_g, -0.99f, 0.99f);
        // Display scattering direction info
        if (this->phase_g > 0.0f) { // Light prefers forward direction
            ImGui::Text("Forward scattering");
        } else if (this->phase_g < 0.0f) { // Light prefers backward direction
            ImGui::Text("Backward scattering");
        } else { // Light scatters equally in all directions
            ImGui::Text("Isotropic scattering");
        }
    }
    
    
    // Noise Controls (Only show when using 3D noise)
    if (this->volume_source == 1) { // 3D Noise source
        ImGui::SliderFloat("Noise Scale", &this->noise_scale, 1.0f, 20.0f);
        ImGui::SliderFloat("Noise Detail", &this->noise_detail, 1.0f, 8.0f);
    }
}


// Lab 2 Task 1: Load VDB volume data file
void VolumeMaterial::loadVDB(std::string file_path)
{
    // Create VDB reader and load the file
    easyVDB::OpenVDBReader* vdbReader = new easyVDB::OpenVDBReader();
    vdbReader->read(file_path);

    // now, read the grid from the vdbReader and store the data in a 3D texture
    estimate3DTexture(vdbReader);
}

// Convert VDB volume data to 3D texture for GPU rendering
void VolumeMaterial::estimate3DTexture(easyVDB::OpenVDBReader* vdbReader)
{
    int resolution = 128;
    float radius = 2.0;

    int convertedGrids = 0;
    int convertedVoxels = 0;

    int totalGrids = vdbReader->gridsSize;
    int totalVoxels = totalGrids * pow(resolution, 3);

    float resolutionInv = 1.0f / resolution;
    int resolutionPow2 = pow(resolution, 2);
    int resolutionPow3 = pow(resolution, 3);

    // read all grids data and convert to texture
    for (unsigned int i = 0; i < totalGrids; i++) {
        easyVDB::Grid& grid = vdbReader->grids[i];
        float* data = new float[resolutionPow3];
        memset(data, 0, sizeof(float) * resolutionPow3);

        // Bbox
        easyVDB::Bbox bbox = easyVDB::Bbox();
        bbox = grid.getPreciseWorldBbox();
        glm::vec3 target = bbox.getCenter();
        glm::vec3 size = bbox.getSize();
        glm::vec3 step = size * resolutionInv;

        grid.transform->applyInverseTransformMap(step);
        target = target - (size * 0.5f);
        grid.transform->applyInverseTransformMap(target);
        target = target + (step * 0.5f);

        int x = 0;
        int y = 0;
        int z = 0;

        for (unsigned int j = 0; j < resolutionPow3; j++) {
            int baseX = x;
            int baseY = y;
            int baseZ = z;
            int baseIndex = baseX + baseY * resolution + baseZ * resolutionPow2;

            if (target.x >= 40 && target.y >= 40.33 && target.z >= 10.36) {
                int a = 0;
            }

            float value = grid.getValue(target);

            int cellBleed = radius;

            if (cellBleed) {
                for (int sx = -cellBleed; sx < cellBleed; sx++) {
                    for (int sy = -cellBleed; sy < cellBleed; sy++) {
                        for (int sz = -cellBleed; sz < cellBleed; sz++) {
                            if (x + sx < 0.0 || x + sx >= resolution ||
                                y + sy < 0.0 || y + sy >= resolution ||
                                z + sz < 0.0 || z + sz >= resolution) {
                                continue;
                            }

                            int targetIndex = baseIndex + sx + sy * resolution + sz * resolutionPow2;

                            float offset = std::max(0.0, std::min(1.0, 1.0 - std::hypot(sx, sy, sz) / (radius / 2.0)));
                            float dataValue = offset * value * 255.f;

                            data[targetIndex] += dataValue;
                            data[targetIndex] = std::min((float)data[targetIndex], 255.f);
                        }
                    }
                }
            }
            else {
                float dataValue = value * 255.f;

                data[baseIndex] += dataValue;
                data[baseIndex] = std::min((float)data[baseIndex], 255.f);
            }

            convertedVoxels++;

            if (z >= resolution) {
                break;
            }

            x++;
            target.x += step.x;

            if (x >= resolution) {
                x = 0;
                target.x -= step.x * resolution;

                y++;
                target.y += step.y;
            }

            if (y >= resolution) {
                y = 0;
                target.y -= step.y * resolution;

                z++;
                target.z += step.z;
            }

            // yield
        }

        // now we create the texture with the data
        // use this: https://www.khronos.org/opengl/wiki/OpenGL_Type
        // and this: https://registry.khronos.org/OpenGL-Refpages/gl4/html/glTexImage3D.xhtml
        this->texture = new Texture();
        this->texture->create3D(resolution, resolution, resolution, GL_RED, GL_FLOAT, false, data, GL_R8);
    }
}
