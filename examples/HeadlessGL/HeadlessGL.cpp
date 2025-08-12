// HeadlessGL.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>

#define GLFW_INCLUDE_NONE
#include <GL/gl3w.h>
#include "GLFW/glfw3.h"

#include "glm/glm.hpp"
#include "glm/ext.hpp"

#include "wander.h"


#ifdef _WIN32

#pragma comment(lib, "OpenGL32.lib")
#pragma comment(lib, "glfw/lib-vc2022/glfw3.lib")

extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
}

extern "C" {
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

#ifdef _WIN64
// TODO - move to wander lib
#pragma comment(lib, "wasmtime.dll.lib")
#endif

#endif

void error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main()
{
    std::cout << "=== Testing LoadFromFile with headless OpenGL context ===" << std::endl;
    
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) {
        std::cerr << "ERROR: Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // Headless

    GLFWwindow* window = glfwCreateWindow(1, 1, "HeadlessGL", NULL, NULL);
    if (!window) {
        std::cerr << "ERROR: Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (gl3wInit() != 0) {
        std::cerr << "ERROR: Failed to initialize gl3w" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "SUCCESS: Created headless OpenGL context" << std::endl;
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;

    std::cout << "Creating wander PAL..." << std::endl;
    auto pal = wander::Factory::CreatePal(wander::EPalType::OpenGL, (void *)window);
    if (!pal) {
        std::cerr << "ERROR: Failed to create wander PAL" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "Creating wander Runtime..." << std::endl;
    auto runtime = wander::Factory::CreateRuntime(pal);
    if (!runtime) {
        std::cerr << "ERROR: Failed to create wander Runtime" << std::endl;
        pal->Release();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "Testing LoadFromFile with Building.rlt..." << std::endl;
    auto renderlet_id_building = runtime->LoadFromFile(L"../Building.rlt");
    std::cout << "LoadFromFile returned renderlet_id: " << renderlet_id_building << std::endl;
    
    if (renderlet_id_building > 0) {
        std::cout << "SUCCESS: LoadFromFile succeeded for Building.rlt" << std::endl;
    } else {
        std::cout << "ERROR: LoadFromFile failed for Building.rlt" << std::endl;
    }

    std::cout << "Testing LoadFromFile with Vector.rlt..." << std::endl;
    auto renderlet_id_vector = runtime->LoadFromFile(L"../Vector.rlt");
    std::cout << "LoadFromFile (Vector.rlt) returned renderlet_id: " << renderlet_id_vector << std::endl;
    
    if (renderlet_id_vector > 0) {
        std::cout << "SUCCESS: LoadFromFile succeeded for Vector.rlt" << std::endl;
    } else {
        std::cout << "ERROR: LoadFromFile failed for Vector.rlt" << std::endl;
    }

    if (renderlet_id_building <= 0 && renderlet_id_vector <= 0) {
        std::cout << "ERROR: Both renderlet files failed to load" << std::endl;
    } else if (renderlet_id_building > 0 && renderlet_id_vector > 0) {
        std::cout << "SUCCESS: Both renderlet files loaded successfully with WASI-GFX integration" << std::endl;
    } else {
        std::cout << "PARTIAL: One renderlet file loaded successfully" << std::endl;
    }

    runtime->Release();
    pal->Release();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
