#include "pch.h"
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
void render_ui();
void RenderText(std::string, float, float, float, glm::vec3);

extern GLuint mvpLoc;
extern GLuint grid_mvpLoc;

using std::cout, std::cerr;


ShaderReader<shader_file_sz, max_tags>* reader = nullptr;
UIState uistate;


void update_MVP_n_send(GLuint mvp_location) {
    glm::mat4 mvp = camera.free_look();
    glUniformMatrix4fv(mvp_location, 1, GL_FALSE, glm::value_ptr(mvp));
}

bool inp;
bool cam_moving = true;
bool draw_field_b = true;

void draw_field_sw() {
    draw_field_b = false;
}

constexpr float move_v = 0.0002;
constexpr float v_limit = 0.02;
glm::vec3 acceleration = { 0.f, 0.f, 0.f };

extern bool ui_mode;
extern bool stopped;
extern bool shot;
int optim_added = false;


bool update_optim = true;
void process_input(GLFWwindow* win, Camera& cam) {

    acceleration = glm::vec3(
        -glm::sign(cam.free_velct.x) * move_v,
        -glm::sign(cam.free_velct.y) * move_v,
        -glm::sign(cam.free_velct.z) * move_v
    );

    /*PROCESS(KEY_D, cam.inc_yaw(2.f), cam.inc_yaw(2.f), nofn());
    PROCESS(KEY_A, cam.inc_yaw(-2.f), cam.inc_yaw(-2.f), nofn());
    PROCESS(KEY_W, cam.inc_pitch(2.f), cam.inc_pitch(2.f), nofn());
    PROCESS(KEY_S, cam.inc_pitch(-2.f), cam.inc_pitch(-2.f), nofn());
    */

    if (!ui_mode) {

        PROCESS(KEY_D,
            acceleration.z = -move_v;cam_moving = true,
            acceleration.z = -move_v;cam_moving = true,
            nofn());


        PROCESS(KEY_A,
            acceleration.z = +move_v;cam_moving = true,
            acceleration.z = +move_v;cam_moving = true,
            nofn());
        PROCESS(KEY_S,
            acceleration.x = +move_v;cam_moving = true,
            acceleration.x = +move_v;cam_moving = true,
            nofn());
        PROCESS(KEY_W,
            acceleration.x = -move_v;cam_moving = true,
            acceleration.x = -move_v;cam_moving = true,
            nofn());
        PROCESS(KEY_LEFT_ALT,
            acceleration.y = -move_v;cam_moving = true,
            acceleration.y = -move_v;cam_moving = true,
            nofn());
        PROCESS(KEY_SPACE,
            acceleration.y = +move_v;cam_moving = true,
            acceleration.y = +move_v;cam_moving = true,
            nofn());
        PROCESS(KEY_DOWN,
            cam.scale_inc(-0.01f);cam_moving = true,
            cam.scale_inc(-0.01f);cam_moving = true,
            nofn());
        PROCESS(KEY_UP,
            cam.scale_inc(0.01f);cam_moving = true,
            cam.scale_inc(0.01f);cam_moving = true,
            nofn());
        PROCESS(KEY_2,
            cam.scale_inc(-0.05f);cam_moving = true,
            cam.scale_inc(-0.05f);cam_moving = true,
            nofn());
        PROCESS(KEY_8,
            cam.scale_inc(0.05f);cam_moving = true,
            cam.scale_inc(0.05f);cam_moving = true,
            nofn());
        PROCESS(KEY_END,
            glfwSetWindowShouldClose(win, true),
            nofn(),
            nofn());
        PROCESS(KEY_ENTER,
            update_rndm_field();
        clear_all(),
            nofn(),
            nofn());

        PROCESS(KEY_LEFT_SHIFT,
            add_optim_at_cursr(camera.free_pos, camera.free_eye, ui_mode),
            add_optim_at_cursr(camera.free_pos, camera.free_eye, ui_mode);
        optim_added = true,
            nofn(),
            nofn(),
            nofn());

        PROCESS(KEY_RIGHT_SHIFT,
            remove_all_optim(),
            nofn(),
            nofn());
        PROCESS(KEY_UP,
            update_all(),
            update_all(),
            nofn());
        PROCESS(KEY_LEFT,
            reset_all(),
            nofn(),
            nofn());
        PROCESS(KEY_K,
            draw_field_sw(),
            draw_field_sw(),
            nofn());


        PROCESS(KEY_BACKSPACE,
            stopped ^= 1;shot ^= stopped,
            nofn(),
            nofn()
        );

        PROCESS(KEY_RIGHT_ALT,
            update_all(); shot ^= stopped,
            nofn(),
            nofn()
        );
    }

  
    PROCESS(KEY_M,
        ui_mode ^= 1,
        nofn(),
        nofn());
    
    bool click = false;
    bool mouse_on = false;

    PROCESS(MOUSE_BUTTON_LEFT,
        click = true,
        click = false; mouse_on = true,
        mouse_on = false;  click = false);

    
    cam_moving = cam.update_camera(acceleration, v_limit) || cam_moving;
    inp = cam_moving || inp;
    camera_close_surface(cam.free_pos);

    // Snapshot the current key/mouse state once, after every PROCESS call
    // has finished using the previous frame's snapshot.
    pressed.clear();
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key) {
        if (glfwGetKey(win, key) == GLFW_PRESS)
            pressed.push_back(key);
    }

    for (int button = GLFW_MOUSE_BUTTON_1; button <= GLFW_MOUSE_BUTTON_LAST; ++button) {
        if (glfwGetMouseButton(win, button) == GLFW_PRESS)
            pressed.push_back(button);
    }

    prev_pressed.swap(pressed);
    uistate.update_state(click, mouse_on);
    chars_pressed.clear();

}


int frame_count = 0;
int main() {

    
    if (optim_added)  frame_count++;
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
    /*for (int i = bound; i < grid_sz - bound; i += 
    10) {
        for (int j = bound; j < grid_sz- bound; j+= 10) {
            new_optimizer(glm::vec3((float)i / grid_sz - 0.5, 0, (float)j / grid_sz - 0.5));
        }
    }*/

    //new_optimizer(glm::vec3(0, 0, 0));Gl
   
    inp = true;
    cam_moving = true;
    int x = 0;

    ui_mode = true;

    bool main_loop_off = false;
    while (!glfwWindowShouldClose(window))
    {
        if (main_loop_off) continue;
        //CLEAR_SCREEN;
        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glDisable(GL_BLEND);
        //RenderText("TEXT workiing ", 0, 0, 1, glm::vec3(1, 1, 1));

        glEnable(GL_DEPTH_TEST);
        
        glEnable(GL_POLYGON_OFFSET_FILL);
        
        glfwPollEvents();
        // we need to PollEvents before we draw to get status of camera is 
        // moving or not .same for ui text input 

        /*PROCESS(KEY_ESCAPE,
            say(GLFW_KEY_ESCAPE),
            nofn(),
            nofn());
            */
        draw_all(cam_moving);

        if (update_optim) update_all();

        if (draw_field_b) draw_field(cam_moving);


        glPolygonOffset(3.0f, 3.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        draw_grid(cam_moving);
      
        glPolygonOffset(1.0f, 1.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        glDisable(GL_POLYGON_OFFSET_FILL);

        glDisable(GL_DEPTH_TEST); 
        //disable depth test for ui and crosshair 
        glEnable(GL_BLEND);
        // bleding enabeled for ui
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
       
        // see the start of loop it depth is enabled and blend is disabeled
       

        if (ui_mode) update_ui();
        render_ui();
        draw_crosshair();

        if (!cam_moving) {
            camera.no_input();
        }

        inp = false;
        cam_moving = false;

        glfwSwapBuffers(window);
     
        draw_field_b = true;
        process_input(window, camera);
        
        

    }

    glDeleteProgram(surface_program);

    glfwDestroyWindow(window);
    glfwTerminate();

    check_all();

    return 0;
}