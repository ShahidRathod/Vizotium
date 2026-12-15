#include "pch.h"
#include "UIrender.h"


PersistantVBO<widgets_n, UiQuadData> widget_vbo;

int widget_size = 0;


GLuint widget_vao;
GLuint widget_program;
GLuint WprojectionLoc;


void setup_widgets() {

    widget_vbo.init_buffer();
    widget_vbo.bind();

    widget_vbo.map_persistant();
    widget_vbo.map_coherent();
    widget_vbo.map_write();
    widget_vbo.upload_persistant();

    widget_vbo.map_full();


    widget_program = glCreateProgram();

    reader->compile_shader_for("widget", GL_VERTEX_SHADER, widget_program);
    reader->compile_shader_for("widget", GL_FRAGMENT_SHADER, widget_program);

    linkprogram(widget_program);

    WprojectionLoc = glGetUniformLocation(widget_program, "projection");

    glGenVertexArrays(1, &widget_vao);
    glBindVertexArray(widget_vao);

    widget_vbo.bind();

    int stride = sizeof(UiQuadData);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadData, pos)
    );

    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadData, edges)
    );

    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    glVertexAttribPointer(
        2, 4, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadData, color)
    );

    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

}


void draw_widgets() {

    if (widget_size == 0) return;

    glUseProgram(widget_program);
    glBindVertexArray(widget_vao);

    glUniformMatrix4fv(
        WprojectionLoc,
        1,
        GL_FALSE,
        glm::value_ptr(projec)
    );

    glDrawArraysInstanced(
        GL_TRIANGLES,
        0,
        6,
        widget_size
    );

}
