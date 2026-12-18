#pragma once

#include "framework/includes.h"
#include "framework/camera.h"
#include "framework/scenenode.h"
#include "framework/light.h"
#include <glm/vec2.hpp>

class VolumeMaterial; //task 1 Forward declaration for VolumeMaterial class so we can use it for pointers then.
class Mesh;

class Application
{
public:
	static Application* instance; //one instance of application
	
	static Camera* camera; //one instance of camera
	std::vector<SceneNode*> node_list; //this is the list for all scene objects (meshes, volumes, lights)
	glm::vec4 ambient_light; // global ambient lighting color and intensity.
	std::vector<Light*> light_list; //list of light sources for illumination.
    glm::vec3 background_color; // Background color
    
    // Volume rendering members for Task 1
        VolumeMaterial* volume_mat; //material for volume rendering
        Mesh* volume_cube; //mesh that contains the volume.
        SceneNode* volume_node; //scene node for the volume

    //window dimensions
	int window_width;
	int window_height;
    
    //rendering flags
	bool flag_grid; //toggle grid display.
	bool flag_wireframe; //toggle wireframe mode

    //application state
	bool close = false; //close application flag
	bool dragging; //mouse dragging state
	glm::vec2 mousePosition; //current mouse position
	glm::vec2 lastMousePosition; //previous mouse position

    //core application methods
	void init(GLFWwindow* window); //initialize application
	void update(float dt); //update game logic
	void render(); //render frame
	void renderGUI(); //render ImGUI interface
	void shutdown(); //cleanup resources.

    //input handling methods.
	void onKeyDown(int key, int scancode);
	void onKeyUp(int key, int scancode);
	void onRightMouseDown();
	void onRightMouseUp();
	void onLeftMouseDown();
	void onLeftMouseUp();
	void onMiddleMouseDown();
	void onMiddleMouseUp();
	void onMousePosition(double xpos, double ypos);
	void onScroll(double xOffset, double yOffset);
	void onWindowSize(int width, int height);
};
