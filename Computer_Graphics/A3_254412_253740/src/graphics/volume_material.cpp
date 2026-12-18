#include "volume_material.h" //task 1, 2 & 3

VolumeMaterial::VolumeMaterial() : Material()
{
    //Here we initialize the parameters
    this->background = glm::vec3(0.86f, 0.93f, 0.95f); // light blue that is the one that we have in the examples from the lab instructions.
    this->absorption = 2.809f; //here is an initial value that also we have in the examples but then can be tunned.
    this->emission_color = glm::vec3(22/255.0f,148/255.0f, 8/255.0f); //task3  emission color GREEN that is also in the examples as it is in RGB we pass it in the axepted cordinates.
    this->step_length = 0.012f; //task2 step lenght from example.
    this->volume_type = 1; //task2 0 = homogeneous, 1 = heterogeneo
    this->shader_type = 1; // task2 0 = absorption, task3 1 = emission-absorption
    
    // TASK 2: Noise parameters for heterogeneous volumes
    this->noise_scale = 5.0f; // Scale factor for noise frequency
    this->noise_detail = 3.0f; // Number of octaves for noise detail
    
    // TASK 1: we initialze with the basic shader and then it will be changed during the render.
    this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/volume.fs");
}

void VolumeMaterial::setUniforms(Camera* camera, glm::mat4 model)
{
    // TASK 1 & 2 & 3: send data from the tasks
    this->shader->setUniform("u_viewprojection", camera->viewprojection_matrix);
    this->shader->setUniform("u_camera_position", camera->eye);
    this->shader->setUniform("u_model", model);
    //TASK 1:
    this->shader->setUniform("u_absorption", this->absorption); //absoprtion coefficient (how much light the volume absorves)
    this->shader->setUniform("u_background", this->background); //background color (the color behind the volume)
    //TASK 2:
    this->shader->setUniform("u_step_length", this->step_length); //step size (dist beween the volume samples)
    this->shader->setUniform("u_volume_type", this->volume_type); //the volume type if it is homogeneous or heterogeneous.
    this->shader->setUniform("u_noise_scale", this->noise_scale);  //how compressed is the noise pattern
    this->shader->setUniform("u_noise_detail", this->noise_detail); // how many detail in the noise
    // TASK3:
    this->shader->setUniform("u_emission_color", this->emission_color); //emission color the volume has own light
    this->shader->setUniform("u_shader_type", this->shader_type); //shader type to know if abosprtion only or emission absorption
}

void VolumeMaterial::render(Mesh* mesh, glm::mat4 model, Camera* camera)
{
    if (mesh) { // if there is a mesh.
        // here we choose which shader we have to chose based on the type of shader.
        if (this->shader_type == 0) { //here we use the volume shader for absorption only model.
            this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/volume.fs");
        } else { //here we use the emission_absoprtion shader for the emissopn absoprtion model.
            this->shader = Shader::Get("../../res/shaders/basic.vs", "../../res/shaders/emission_absorption.fs");
        }
        
        if (this->shader) { //if it loaded correctly
            this->shader->enable(); // we enable it
            setUniforms(camera, model); // we set the variables.
            mesh->render(GL_TRIANGLES); //  and draw the triangles
            this->shader->disable(); //then we disable it.
        }
    }
}

void VolumeMaterial::renderInMenu()
{
    //here we put waht we want to see in the menu to change the options.
    
    // TASK3: include all shader types inorder to select which one are we interested.
    const char* shader_types[] = { "Absorption", "Emission-Absorption" };
    ImGui::Combo("Shader Type", &this->shader_type, shader_types, 2);
    
    // TASK2: Ray marching parameters asked to be shown
    ImGui::SliderFloat("Step Length", &this->step_length, 0.004f, 0.1f);
    ImGui::SliderFloat("Absorption", &this->absorption, 0.0f, 5.0f);
    
    // TASK 3: we can control the emission color.
    if (this->shader_type == 1) {
        ImGui::ColorEdit3("Emission Color", (float*)&this->emission_color);
    }
    
    // TASK 2: also the type of volume.
    const char* volume_types[] = { "Homogeneous", "Heterogeneous" };
    ImGui::Combo("Volume Type", &this->volume_type, volume_types, 2);
    
    // TASK 2: Noise controls for heterogeneous volues.
    if (this->volume_type == 1) {
        ImGui::SliderFloat("Noise Scale", &this->noise_scale, 1.0f, 20.0f);
        ImGui::SliderFloat("Noise Detail", &this->noise_detail, 1.0f, 8.0f);
    }
}
