#include "application.h"
#include "graphics/volume_material.h"

//initialize static members
Application* Application::instance = nullptr;
bool render_wireframe = false;
Camera* Application::camera = nullptr;


void Application::init(GLFWwindow* window)
{
    this->instance = this;//set singleton instance
    glfwGetFramebufferSize(window, &this->window_width, &this->window_height); //get window dimensions for viewport setup

    // OpenGL flags
    glEnable(GL_CULL_FACE); // render both sides of every triangle
    glEnable(GL_DEPTH_TEST); // check the occlusions using the Z buffer

    // Create camera
    this->camera = new Camera();
    this->camera->lookAt(glm::vec3(1.f, 1.5f, 4.f), glm::vec3(0.f, 0.0f, 0.f), glm::vec3(0.f, 1.f, 0.f)); // Position camera at (1,1.5,4) looking at origin with Y-up
    this->camera->setPerspective(60.f, this->window_width / (float)this->window_height, 0.1f, 500.f); // set the projection to perspective

    // Initialize rendering flags
    this->flag_grid = true; // Show grid by default
    this->flag_wireframe = false;// Wireframe mode off by default
    this->background_color = glm::vec3(0.53f, 0.81f, 0.92f); // Set background color

    /*this->ambient_light = glm::vec4(0.75f, 0.75f, 0.75f, 1.f);*/

    /* ADD NODES TO THE SCENE
    SceneNode* example = new SceneNode("Example Node");
    example->mesh = Mesh::Get("../../res/meshes/sphere.obj");
    example->material = new StandardMaterial();
    this->node_list.push_back(example); */
    
    // TASK 1: Create volume node for volume rendering
       SceneNode* volume_node = new SceneNode("Volume_Node"); //we create  scene node with name
       volume_node->mesh = Mesh::Get("../../res/meshes/cube.obj.mbin"); // we use the cube as volume container.
       volume_node->material = new VolumeMaterial(); //we create volume rendering material.
    
    // Lab 2 Task 1: Load VDB volume data
    VolumeMaterial* volume_mat = static_cast<VolumeMaterial*>(volume_node->material);
        volume_mat->loadVDB("../../res/vdb/bunny_cloud.vdb"); //we load bunny cloud volume data.
       this->node_list.push_back(volume_node); //we add volume to the scene by including in the node list.
    
    // Lab 2 Task 2: Add a light source for scattering
    // Create light at position (1.5,1.0,1.0) with intensity 15 and white color
    Light* light = new Light(glm::vec3(1.5f, 1.0f, 1.0f)/*position*/, 15.0f/*intensity*/, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f)/*color*/);
        
    // Add to both light list (for illumination) and node list (for rendering debug sphere)
        this->light_list.push_back(light);
        this->node_list.push_back(light);

}
    


void Application::update(float dt)
{
    // Mouse update
    glm::vec2 delta = this->lastMousePosition - this->mousePosition;
    if (this->dragging) {
        this->camera->orbit(-delta.x * dt, delta.y * dt);
    }
    this->lastMousePosition = this->mousePosition;
}

void Application::render()
{
    // // Set background color using current background_color variable that we established before.
    glClearColor(background_color.r, background_color.g, background_color.b, 1.0f);

    // Clear color buffer and depth buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Set flags
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    
    //render all scene nodes
    for (unsigned int i = 0; i < this->node_list.size(); i++)
    {
        // Render node with current material
        this->node_list[i]->render(this->camera);
        // Render wireframe overlay if enabled
        if (this->flag_wireframe) this->node_list[i]->renderWireframe(this->camera);
    }

    // Draw reference grid if enabled
    if (this->flag_grid) drawGrid();
}

void Application::renderGUI()
{
    // Create ImGUI tree node for scene controls
    if (ImGui::TreeNodeEx("Scene", ImGuiTreeNodeFlags_DefaultOpen))
    {
        // TASK1: Background color control
        ImGui::ColorEdit3("Background color", (float*)&this->background_color);
        ImGui::ColorEdit3("Ambient light", (float*)&this->ambient_light);
        
        // Camera controls subtree
        if (ImGui::TreeNode("Camera")) {
            this->camera->renderInMenu(); // Render camera controls
            ImGui::TreePop();
        }
        
        // Render UI for all scene nodes
        unsigned int count = 0;
        std::stringstream ss;
        for (auto& node : this->node_list) {
            ss << count;
            if (ImGui::TreeNode(node->name.c_str())) {
                node->renderInMenu(); // Render node-specific controls
                ImGui::TreePop();
            }
        }
        ImGui::TreePop();
    }
}

void Application::shutdown() { }

// keycodes: https://www.glfw.org/docs/3.3/group__keys.html
void Application::onKeyDown(int key, int scancode)
{
    switch (key) {
    case GLFW_KEY_ESCAPE: // quit
        close = true;
        break;
    case GLFW_KEY_R:
        Shader::ReloadAll();
        break;
    }
}

// keycodes: https://www.glfw.org/docs/3.3/group__keys.html
void Application::onKeyUp(int key, int scancode)
{
    switch (key) {
    case GLFW_KEY_T:
        std::cout << "T released" << std::endl;
        break;
    }
}

void Application::onRightMouseDown()
{
    this->dragging = true;
    this->lastMousePosition = this->mousePosition;
}

void Application::onRightMouseUp()
{
    this->dragging = false;
    this->lastMousePosition = this->mousePosition;
}

void Application::onLeftMouseDown()
{
    this->dragging = true;
    this->lastMousePosition = this->mousePosition;
}

void Application::onLeftMouseUp()
{
    this->dragging = false;
    this->lastMousePosition = this->mousePosition;
}

void Application::onMiddleMouseDown() { }

void Application::onMiddleMouseUp() { }

void Application::onMousePosition(double xpos, double ypos) { }

void Application::onScroll(double xOffset, double yOffset)
{
    int min = (int)this->camera->min_fov;
    int max = (int)this->camera->max_fov;

    if (yOffset < 0) {
        this->camera->fov += 4.f;
        if (this->camera->fov > max) {
            this->camera->fov = (float)max;
        }
    }
    else {
        this->camera->fov -= 4.f;
        if (this->camera->fov < min) {
            this->camera->fov = (float)min;
        }
    }
    this->camera->updateProjectionMatrix();
}

void Application::onWindowSize(int width, int height)
{
    glViewport(0, 0, width, height);
    this->camera->setAspectRatio(width / (float)height);
    this->camera->updateProjectionMatrix();
}
