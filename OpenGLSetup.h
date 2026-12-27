#include "pch.h"

#pragma once
#include <utf8cpp/utf8.h>
#include "Camera.h"
#include "debug.h"
#include "grid.h"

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

extern bool win_resized ;
extern bool inp;
extern bool cam_moving;
extern glm::vec2 ch_mapscale;
extern glm::mat4 projec;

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
    if (!ui_mode) cam_moving = true;
    inp = true;

}


// Handles both keyboard keys (GLFW_KEY_*) and mouse buttons
// (GLFW_MOUSE_BUTTON_*). Mouse buttons occupy 0..7, keys start at 32.
inline bool input_down(GLFWwindow* win, int input) {
    if (input >= GLFW_KEY_SPACE && input <= GLFW_KEY_LAST)
        return glfwGetKey(win, input) == GLFW_PRESS;
    return glfwGetMouseButton(win, input) == GLFW_PRESS;
}


template <typename Fn1, typename Fn2, typename Fn3>
inline void process_state(bool curr, bool prev, Fn1 fn1, Fn2 fn2, Fn3 fn3) {
    if (curr && !prev) { fn1(); }
    else if (curr && prev) { fn2(); }
    else if (!curr && prev) { fn3(); }
}


#define PROCESS(input, fn1, fn2, fn3)                           \
    do {                                                        \
        constexpr int input_code = GLFW_##input;                \
        bool curr = input_down(app_window, input_code);                \
        bool prev = false;                                      \
        for (auto& k : prev_pressed) {                          \
            if (k == input_code) {                              \
                prev = true;                                    \
                break;                                          \
            }                                                   \
        }                                                       \
        process_state(curr, prev,                               \
            [&] { fn1; }, [&] { fn2; }, [&] { fn3; });          \
        if (curr) inp = true;                                   \
    } while (0)

#define CLEAR_SCREEN std::cout << "\033[2J\033[1;1H"
#define glerror(str)  std::cout <<  str << glGetError() << "\n";



inline std::string chars_pressed;

inline void character_callback(GLFWwindow* window, unsigned int codepoint)
{
    if (!ui_mode) return;
    
    say(character_callback);
    dbg(char(codepoint));

    utf8::append((char32_t)codepoint, chars_pressed);
    dbg(chars_pressed);


}

inline GLFWwindow* app_window;

// Input state shared by every translation unit that includes this header.
// Kept in one frame snapshot so the PROCESS macro has previous-frame state.
inline std::vector<int> pressed, prev_pressed;

inline void nofn() {}

inline bool was_pressed(int key) {
    return  glfwGetKey(app_window, key) == GLFW_PRESS;

}


inline GLFWwindow* make_window() {

    if (!glfwInit()) std::exit(EXIT_FAILURE);

    glfwWindowHint(GLFW_SAMPLES, 8);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
   

    GLFWwindow* window =
        glfwCreateWindow(winwidth, winheight, "vizotium", nullptr, nullptr);

    app_window = window;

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
    glfwSetCharCallback(window, character_callback);

    glEnable(GL_MULTISAMPLE);

    // other glEnable function are in the main render loop
    // not draw function - that makes hard to reason about hte behaviour
    

    glViewport(0, 0, 1280, 720);

    return window;
}



struct CellPerspective {

    float quad[4];
    glm::vec3 position;
    glm::vec3 origin;
    glm::vec3 relative;
    int xi, yi;

    CellPerspective() {}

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

        glm::vec3 edge_x, edge_z;
        get_edges(edge_x, edge_z);

        return glm::vec3(edge_x.y, 0, edge_z.y);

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

inline bool bound(float s,float v,float e) {
    return s < v && v < e;
}

constexpr float open_bound_relax = 1;

inline bool open_bound_UI(float s, float v, float e) {
    return s - open_bound_relax <= v && v <= e + open_bound_relax;
}

inline bool open_bound(float x) {
    return -0.5f <= x && x <= 0.5f;
}

inline bool is_at_surface(glm::vec3 pos) { 
    return bound(pos.x) && bound(pos.z); 
}

template<glm::length_t L, typename T, glm::qualifier Q>
inline bool bound(
    glm::vec<L, T, Q> s,
    glm::vec<L, T, Q> v,
    glm::vec<L, T, Q> e
) {
    for (glm::length_t i = 0; i < L; ++i) {
        if (!bound(s[i], v[i], e[i]))
            return false;
    }
    return true;
}

template<glm::length_t L, typename T, glm::qualifier Q>
inline bool UIbound(
    glm::vec<L, T, Q> s,
    glm::vec<L, T, Q> v,
    glm::vec<L, T, Q> e
) {
    for (glm::length_t i = 0; i < L; ++i) {
        if (!open_bound_UI(s[i], v[i], e[i]))
            return false;
    }
    return true;
}


inline bool open_is_at_surface(glm::vec3 pos) {
    return open_bound(pos.x) && open_bound(pos.z);
}


extern glm::vec2  crosshair_pos;
struct UIState {
    glm::vec2 mouse_pos = glm::vec2(0);
    bool click = false, mouse_on = false;


    void update_state(bool clk,
        bool mous_on) {

        mouse_pos = glm::vec2(
            (crosshair_pos.x + 1) * .5 * winwidth,
            (crosshair_pos.y + 1) * .5 * winheight);
        click = clk;
        mouse_on = mous_on;
    }
};

void update_ui();

extern UIState uistate;


inline void invert_color(glm::vec4& color) {
    for (int i = 0; i < 3; i++)
    {
        color[i] = 1 - color[i];
    }
}


extern bool main_loop_off;