
#include "pch.h"

#include "OpenGLSetup.h"
#include "textrender.h"

#include <vector>
#include <string>
#include <utility>
#include <cstddef>
#include <stdexcept>

constexpr int widgets_n = 30;


struct RectangleBuffer {
    glm::vec2 pos;
    glm::vec2 edges;
    glm::vec4 color;
};

PersistantVBO<widgets_n, RectangleBuffer> widget_vbo;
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

    int stride = sizeof(RectangleBuffer);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(RectangleBuffer, pos)
    );

    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(RectangleBuffer, edges)
    );

    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    glVertexAttribPointer(
        2, 4, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(RectangleBuffer, color)
    );

    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    glBindVertexArray(0);
}


void draw_widgets() {

    if (widget_size == 0) return;

    glUseProgram(widget_program);
    glBindVertexArray(widget_vao);

    projec = glm::ortho(0.0f, winwidth, 0.0f, winheight); // projec in header;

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

    glBindVertexArray(0);
}



struct Rectangle {

    int indx = -1;

    Rectangle(RectangleBuffer recb) {

        if (widget_size >= widgets_n) {
            throw std::length_error("INCREASE : widgets_n");
        }

        indx = widget_size;

        widget_vbo.data[widget_size] = recb;
        widget_size++;
    }

    glm::vec2& Pos() { return widget_vbo.data[indx].pos; }
    glm::vec2& Edges() { return widget_vbo.data[indx].edges; }
    glm::vec4& Color() { return widget_vbo.data[indx].color; }
};


template <typename T>
struct InteractFn {

    using FnT = void(*)(T&);

    FnT func = nullptr;

    void call(T& widget) {
        if (func) func(widget);
    }

    InteractFn() {}

    InteractFn(FnT fn)
        : func(fn) {

    }
};


template<typename T>
struct Interactive : Rectangle {

    using InteractFnT = InteractFn<T>;

    InteractFnT cursr_on, click;

    bool prev_cursr_on = false;
    bool cursr_on_now = false;

    Interactive(
        RectangleBuffer recb,
        InteractFnT crsr_on = {},
        InteractFnT clk = {}
    )
        : Rectangle(recb),
        cursr_on(crsr_on),
        click(clk)
    {
    }
};


struct Button : Interactive<Button> {

    using InteractFnT = InteractFn<Button>;
    std::string text;

    Button(
        RectangleBuffer recb,
        std::string text,
        InteractFnT crsr_on = {},
        InteractFnT clk = {}
    )
        : Interactive<Button>(recb, crsr_on, clk),
        text(std::move(text))
    {
    }
};


template <typename T>
struct ProcessArray {

    std::vector<T> arr;
   
    void process_click(glm::vec2 mouse_pos, bool click, bool mouse_on) {

        for (auto& i : arr) {

            say(checking button);
            
            dbg_iter(mouse_pos, 2);
            dbg_iter(i.Pos(), 2);
            dbg_iter(i.Edges(), 2);

            bool on_button = bound(i.Pos(), mouse_pos, i.Pos() + i.Edges());
            dbg(on_button);

            i.cursr_on_now = on_button;
            i.cursr_on.call(i);
            if (on_button && click) i.click.call(i);
            i.prev_cursr_on = on_button;
        }

    }

    void add(T obj) {
        arr.push_back(std::move(obj));
    }
};


constexpr glm::vec4 button_clr = glm::vec4(0.2f, 0.6f, 1.f, 0.8f);
constexpr glm::vec4 button_clr_on = glm::vec4(0.6f, 0.6f, 1.f, 0.8f);


ProcessArray<Button> buttons;

extern glm::vec2 crosshair_pos;

void process_buttons(bool click, bool mouse_on) {

    glm::vec2 screen_pos(
        (crosshair_pos.x + 1) * .5 * winwidth,
        (crosshair_pos.y + 1) * .5 * winheight);

    buttons.process_click(screen_pos, click, mouse_on);

}

void on_button(Button& btn) {

    if (!btn.prev_cursr_on && btn.cursr_on_now) {
        btn.Color() = button_clr_on;
    }
   
    if (btn.prev_cursr_on && !btn.cursr_on_now) {
        btn.Color() = button_clr;
    }

}

void UI_setup() {

    init_quad();
    init_font_face();
    init_character_textures();
    setup_text_program();

    setup_widgets();

    buttons.add(Button{
        {
            { 50.f, 50.f },
            { 200.f, 60.f },
            button_clr
        },
        "Click me",on_button
        });

}
