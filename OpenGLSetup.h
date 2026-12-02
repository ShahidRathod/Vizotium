#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/projection.hpp>
#include "Camera.h"
#include "debug.h"

#include <chrono>

#define RED "\x1b[31m"
#define RESET "\x1b[0m"

inline GLuint compile_shader(GLenum type, const char* src,GLint &success) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char log[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, log);
        std::cerr <<RED<< log << '\n'<<RESET;
    }

    return shader;
}



inline void linkprogram(GLuint prog) {
    glLinkProgram(prog);

    GLint success;
    glGetProgramiv(prog, GL_LINK_STATUS, &success);

    if (!success) {
        char log[1024];
        glGetProgramInfoLog(prog, 1024, nullptr, log);
        std::cerr << log << '\n';
    }
}

#include "glbuffers.h"
#include "ShaderLoader.h"

inline float winwidth = 1280;
inline float winheight = 720;

inline Camera camera;

extern glm::vec2 mapscale;
inline constexpr float map_scale = 0.75f; // 25% smaller than the previous map size
void update_map_offsets();
extern const int  grid_sz;
extern bool win_resized ;
extern bool inp;
extern glm::vec2 ch_mapscale;

inline void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
    winwidth = float(width);
    winheight = float(height);

    camera.mouse_x_centre = winwidth / 2;
    camera.mouse_y_centre = winheight / 2;

    camera.aspect = winwidth / winheight;

    mapscale = map_scale * glm::normalize(glm::vec2{ height,width });
    
    ch_mapscale = glm::vec2{ width,height };

    update_map_offsets();
    win_resized = true;
}

void update_crosshair_pos(float, float);

inline void mouse_callback(GLFWwindow*, double x, double y) {

    camera.calibrate_eye(x, y);
    update_crosshair_pos(x, y);

    inp = true;
}

namespace Time {

    using namespace std::chrono;

    struct TimeObj {

    };
}
inline Time::TimeObj program_time{};


inline GLFWwindow* make_window() {

    if (!glfwInit()) std::exit(EXIT_FAILURE);

    glfwWindowHint(GLFW_SAMPLES, 8);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
   

    GLFWwindow* window =
        glfwCreateWindow(winwidth, winheight, "vizotium", nullptr, nullptr);

    if (!window) {
        glfwTerminate();
        std::exit(EXIT_FAILURE);
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        glfwTerminate();
        std::exit(EXIT_FAILURE);
    }

    //glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);

    //glEnable(GL_DEBUG_OUTPUT);
    //glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);

    /*glDebugMessageCallback([](GLenum source, GLenum type, GLuint id, GLenum severity,
        GLsizei length, const GLchar* message, const void* userParam) {
            fprintf(stderr, "\n\nGL CALLBACK: %s type = 0x%x\n severity = 0x%x\n message = %s\n",
                (type == GL_DEBUG_TYPE_ERROR ? "** GL ERROR **" : ""), type, severity, message);
        }, nullptr);
        */

    glViewport(0, 0, 1280, 720);

    return window;
}

#define PROCESS_KEY(key, fn1, fn2, fn3)                         \
    do {                                                        \
        bool curr = glfwGetKey(win, GLFW_KEY_##key) == GLFW_PRESS; \
        bool prev = false;                                      \
        for (auto& k : prev_pressed) {                          \
            if (k == GLFW_KEY_##key) {                          \
                prev = true;                                    \
                break;                                          \
            }                                                   \
        }                                                       \
        if (curr && !prev) { fn1; }                             \
        else if (curr && prev) { fn2; }                         \
        else if (!curr && prev) { fn3; }                        \
        if (curr) inp = true;                                   \
    } while (0)

#define CLEAR_SCREEN std::cout << "\033[2J\033[1;1H"
#define glerror(str)  std::cout <<  str << glGetError() << "\n";






struct CellPerspective {

    float quad[4];
    glm::vec3 position;
    glm::vec3 origin;
    glm::vec3 relative;
    int xi, yi;

    int to_grid(float x, int sz) { return (int)((x + 0.5f) * sz); }
    float cell_pos(int i, int sz) { return (float)i / sz - 0.5f; }

    void get_edges(glm::vec3 & x, glm::vec3 & z) {

        z = glm::vec3(0.0f, (quad[2] - quad[0]) * grid_sz, 1.0f);
        x = glm::vec3(1.0f, (quad[1] - quad[0]) * grid_sz, 0.0f);

    }

    glm::vec3 normal() {

        glm::vec3 edge_x, edge_z;
        get_edges(edge_x,edge_z);

        //dbg_iter(edge_x, 3);
        //dbg_iter(edge_z, 3);

        return glm::normalize(glm::cross(edge_z, edge_x));

    }

    glm::vec3 gradient() {

        glm::vec3 edge_x, edge_z, dx, dz;
        get_edges(edge_x, edge_z);

        dz = edge_z * (quad[2] - quad[0]);
        dx = edge_x * (quad[1] - quad[0]);

        return glm::normalize(dx + dz);

    }

    CellPerspective(glm::vec3 pos, float* cell_heights) {

        position = pos;
        xi = to_grid(pos.x, grid_sz);
        yi = to_grid(pos.z, grid_sz);
        
        //dbg(xi, yi);
      

        quad[0] = cell_heights[xi + yi * grid_sz];
        quad[1] = cell_heights[xi + 1 + yi * grid_sz];
        quad[2] = cell_heights[xi + (yi + 1) * grid_sz];
        quad[3] = cell_heights[xi + 1 + (yi + 1) * grid_sz];


        //dbg_iter_multi(cell_heights, grid_sz*grid_sz, grid_sz);

        //dbg_iter_multi(quad, 4, 2);
       /* cell_heights[xi + yi * grid_sz] = 1;
        cell_heights[xi + 1 + yi * grid_sz] = 1;
        cell_heights[xi + (yi + 1) * grid_sz] = 1;
        cell_heights[xi + 1 + (yi + 1) * grid_sz] = 1;
        */

        //dbg_iter(position, 3);

        origin = glm::vec3(cell_pos(xi, grid_sz), quad[0], cell_pos(yi, grid_sz));
        
        //dbg_iter(origin, 3);

        relative = position - origin;
        //dbg_iter(relative, 3);
    }

    glm::vec3 point_on_quad() {

        return position -= glm::proj(relative, normal());
    }

   

};


inline bool bound(float x) { 
    return -0.5f < x && x < 0.5f;
}

inline bool open_bound(float x) {
    return -0.5f <= x && x <= 0.5f;
}

inline bool is_at_surface(glm::vec3 pos) { 
    return bound(pos.x) && bound(pos.z); 
}

inline bool open_is_at_surface(glm::vec3 pos) {
    return open_bound(pos.x) && open_bound(pos.z);
}



