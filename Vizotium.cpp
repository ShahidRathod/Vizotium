#include "pch.h"
#include <iostream>
#include <cstdlib>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "OpenGLSetup.h"


GLuint surface_setup();
void grid_setup();
void optimizer_setup();
void update_mapscale();
void draw_field(bool);
void update_rndm_field();
void draw_grid(bool);
void draw_all(bool);
void clear_all();
void reset_all();
void update_all();
void new_optimizer(glm::vec3);
bool camera_close_surface(glm::vec3& );
void check_all();
void draw_crosshair();
void setup_crosshair();
void remove_all_optim();
void add_optim_at_cursr(glm::vec3,glm::vec3,bool);
void UI_setup();
void draw_widgets();
void process_buttons(bool);

void RenderText(std::string, float, float, float, glm::vec3);

extern GLuint mvpLoc;
extern GLuint grid_mvpLoc;

using std::cout, std::cerr;


ShaderReader<shader_file_sz, max_tags>* reader = nullptr;

void update_MVP_n_send(GLuint mvp_location) {
    glm::mat4 mvp = camera.free_look();
    glUniformMatrix4fv(mvp_location, 1, GL_FALSE, glm::value_ptr(mvp));
}


bool inp;
bool draw_field_b = true;

void draw_field_sw() {

    draw_field_b = false;

}
constexpr float move_v = 0.0002;
constexpr float v_limit = 0.02;

glm::vec3 acceleration = { 0.f, 0.f, 0.f };
std::vector<int> pressed, prev_pressed;

void nofn() {}

extern bool ui_mode;

extern bool stopped;
extern bool shot;

bool update_optim = true;
bool click = false;
void process_input(GLFWwindow* win, Camera& cam) {

    acceleration = glm::vec3(
        -glm::sign(cam.free_velct.x) * move_v,
        -glm::sign(cam.free_velct.y) * move_v,
        -glm::sign(cam.free_velct.z) * move_v
    );

    /*PROCESS_KEY(D, cam.inc_yaw(2.f), cam.inc_yaw(2.f), nofn());
    PROCESS_KEY(A, cam.inc_yaw(-2.f), cam.inc_yaw(-2.f), nofn());
    PROCESS_KEY(W, cam.inc_pitch(2.f), cam.inc_pitch(2.f), nofn());
    PROCESS_KEY(S, cam.inc_pitch(-2.f), cam.inc_pitch(-2.f), nofn());
    */

    PROCESS_KEY(D,
        acceleration.z = -move_v;cam_moving = true,
        acceleration.z = -move_v;cam_moving = true,
        nofn());
    PROCESS_KEY(A, 
        acceleration.z = +move_v, 
        acceleration.z = +move_v, 
        nofn());
    PROCESS_KEY(S, 
        acceleration.x = +move_v, 
        acceleration.x = +move_v, 
        nofn());
    PROCESS_KEY(W, 
        acceleration.x = -move_v, 
        acceleration.x = -move_v, 
        nofn());
    PROCESS_KEY(LEFT_ALT, 
        acceleration.y = -move_v, 
        acceleration.y = -move_v, 
        nofn());
    PROCESS_KEY(SPACE, 
        acceleration.y = +move_v, 
        acceleration.y = +move_v, 
        nofn());
    PROCESS_KEY(DOWN, 
        cam.scale_inc(-0.01f), 
        cam.scale_inc(-0.01f), 
        nofn());
    PROCESS_KEY(UP, 
        cam.scale_inc(0.01f), 
        cam.scale_inc(0.01f), 
        nofn());
    PROCESS_KEY(2, 
        cam.scale_inc(-0.05f), 
        cam.scale_inc(-0.05f), 
        nofn());
    PROCESS_KEY(8, 
        cam.scale_inc(0.05f), 
        cam.scale_inc(0.05f), 
        nofn());
    PROCESS_KEY(END, 
        glfwSetWindowShouldClose(win, true), 
        nofn(), 
        nofn());
    PROCESS_KEY(ENTER,
        update_rndm_field();
    clear_all(),
        nofn(),
        nofn());

    PROCESS_KEY(LEFT_SHIFT,
        add_optim_at_cursr(camera.free_pos, camera.free_eye, ui_mode),
        add_optim_at_cursr(camera.free_pos, camera.free_eye, ui_mode),
        nofn(),
        nofn());

    PROCESS_KEY(RIGHT_SHIFT,
        remove_all_optim(),
        nofn(),
        nofn());
    PROCESS_KEY(UP, 
        update_all(), 
        update_all(), 
        nofn());
    PROCESS_KEY(LEFT, 
        reset_all(), 
        nofn(), 
        nofn());
    PROCESS_KEY(K, 
        draw_field_sw(), 
        draw_field_sw(), 
        nofn());
    PROCESS_KEY(ESCAPE,
        ui_mode ^= 1,
        nofn(),
        nofn());

    PROCESS_KEY(BACKSPACE,
        stopped ^= 1;shot^=stopped,
        nofn(),
        nofn()
    );

    PROCESS_KEY(RIGHT_ALT,
        update_all(); shot ^= stopped,
        nofn(),
        nofn()
    );

    
    inp = cam.update_camera(acceleration, v_limit) || inp;
    camera_close_surface(cam.free_pos);

    // Snapshot the current key state once, after every PROCESS_KEY call
    // has finished using the previous frame's snapshot.
    pressed.clear();
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
        if (glfwGetKey(win, key) == GLFW_PRESS)
            pressed.push_back(key);
    }
    prev_pressed.swap(pressed);

}


int main() {

    ShaderReader<shader_file_sz, max_tags> shader_reader("shaders.h");
    reader = &shader_reader;
    mat_debug = false;

    GLFWwindow* window = make_window();
    framebuffer_size_callback(window, winwidth, winheight);


    GLuint surface_program = surface_setup();
    grid_setup();
    optimizer_setup();
    setup_crosshair();
    UI_setup();

    int bound = 0;
    /*for (int i = bound; i < grid_sz - bound; i += 10) {
        for (int j = bound; j < grid_sz- bound; j+= 10) {
            new_optimizer(glm::vec3((float)i / grid_sz - 0.5, 0, (float)j / grid_sz - 0.5));
        }
    }*/

    //new_optimizer(glm::vec3(0, 0, 0));Gl
   
    inp = true;
    int x = 0;
    while (!glfwWindowShouldClose(window))
    {
        //CLEAR_SCREEN;
       
        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_POLYGON_OFFSET_FILL);

        draw_crosshair();
        draw_widgets();
        if (update_optim) update_all();

        if (draw_field_b) draw_field(inp);


        glPolygonOffset(3.0f, 3.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        draw_grid(inp);

        glPolygonOffset(1.0f, 1.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        draw_all(inp);
        //add_optim_at_cursr(camera.free_pos, camera.free_eye, ui_mode),

        glDisable(GL_POLYGON_OFFSET_FILL);
        if (inp) {

          /*  camera.debug_eye_angles();
            cout << "\nfree position: ";
            print_vec(camera.free_position);
            cout << "\nfree eye: ";
            print_vec(camera.free_eye);

            cout << "\nfree eye_p: ";
            print_vec(camera.free_eye_p);
            */
        }

        else {
            camera.no_input();
        }

        inp = false;

        glfwSwapBuffers(window);
        glfwPollEvents();
        draw_field_b = true;
        process_input(window, camera);
        
    }

    glDeleteProgram(surface_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    check_all();

    return 0;
}