#include "pch.h"
#include "OpenGlSetup.h"
#include "glbuffers.h"
#include "ShaderLoader.h"

glm::vec2 crosshair_pos = glm::vec2(0);
glm::vec2 crosshair_pos_screen = glm::vec2(0);

GLuint crosshair_posLoc;
GLuint screenscaleLoc;

GLuint crosshair_program;
GLuint crosshair_VAO;

float mouse_x = 0, mouse_y = 0;
glm::vec2 ch_mapscale;


bool ui_mode = false;

void update_crosshair_pos(float x ,float y ) {
    //crosshair_pos += glm::vec2(x - mouse_x, y - mouse_y) / 100.f;
    crosshair_pos_screen = glm::vec2(x, y);

    if (ui_mode) {
        //dbg(x, y);
        //dbg_iter(ch_mapscale, 2);
        crosshair_pos =
            2.f * glm::vec2(x, -y) / ch_mapscale + glm::vec2(-1, 1);

        //mouse_x = x;
        //mouse_y = y;
    }
    else {
        crosshair_pos = glm::vec2(0, 0);
        crosshair_pos_screen = glm::vec2(winwidth / 2, winheight / 2);
    }

}

void centre_crosshair(float x , float y) {
    mouse_x = x;
    mouse_y = y;
}



void setup_crosshair() {

    crosshair_program = glCreateProgram();

    reader->compile_shader_for("crosshair", GL_VERTEX_SHADER,crosshair_program);
    reader->compile_shader_for("crosshair", GL_FRAGMENT_SHADER, crosshair_program);

    linkprogram(crosshair_program);

    crosshair_posLoc = glGetUniformLocation(crosshair_program, "position");
    screenscaleLoc = glGetUniformLocation(crosshair_program, "mapscale");

    glGenVertexArrays(1, &crosshair_VAO);
}


void draw_crosshair() {

    glUseProgram(crosshair_program);
  
    glBindVertexArray(crosshair_VAO);

    glUniform2fv(crosshair_posLoc, 1, glm::value_ptr(crosshair_pos));
    glUniform2fv(screenscaleLoc, 1, glm::value_ptr(mapscale));

    glDrawArrays(GL_TRIANGLES, 0, 12);

    glBindVertexArray(0);
}


