#include "light.h"

#include "ImGuizmo.h"

Light::Light(glm::vec3 position, float intensity, glm::vec4 color)
{
	this->type = NODE_LIGHT; //set node type to light
    //geberate unique bame for light
	this->name = std::string("Light" + std::to_string(this->lastNameId));
    //position light in world space
	this->model = glm::translate(this->model, position);
	
	this->intensity = intensity; //set light brightness

	// Create a debug sphere mesh
	this->mesh = Mesh::Get("../../res/meshes/sphere.obj.mbin");// Create  sphere to visualize light position
    
	this->model = glm::scale(this->model, glm::vec3(0.1f)); // Scale sphere to 10% size
	this->material = new FlatMaterial(color); // Simple material for debug sphere
}

void Light::setUniforms(Shader* shader, const glm::mat4& model)
{
    // Extract world position from model matrix
	glm::vec3 position = glm::vec3(this->model[3][0], this->model[3][1], this->model[3][2]);

    // Transform light position to volume's local space for ray marching
	glm::mat4 inverseModel = glm::inverse(model);
	glm::vec4 temp = glm::vec4(position, 1.0);
	temp = inverseModel * temp;
	glm::vec3 local_pos = glm::vec3(temp.x / temp.w, temp.y / temp.w, temp.z / temp.w);
    
    //Send light properties to shader.
	shader->setUniform("u_light_intensity", this->intensity);
	shader->setUniform("u_light_color", this->material->color);
	shader->setUniform("u_light_position", position);
	shader->setUniform("u_local_light_position", local_pos);
}

void Light::renderInMenu()
{
    //display llight node type
	ImGui::Text("Node Type: %s", typeToString(this->type).c_str());
    //light position controls using ImGuizmo decomposition
	float matrixTranslation[3], matrixRotation[3], matrixScale[3];
	ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(this->model), matrixTranslation, matrixRotation, matrixScale);
	ImGui::DragFloat3("Position", matrixTranslation, 0.1f); // Position drag controls
	ImGuizmo::RecomposeMatrixFromComponents(matrixTranslation, matrixRotation, matrixScale, glm::value_ptr(this->model));
    // Light intensity slider
	ImGui::SliderFloat("Intensity", (float*)&this->intensity, 0.f, 50.f);
    // Render material controls (color, etc.)
	material->renderInMenu();
}
