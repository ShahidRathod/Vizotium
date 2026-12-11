#include "pch.h"

#include "OpenGLSetup.h"
#include "textrender.h"

#include <vector>
#include <string>
#include <utility>
#include <cstddef>
#include <stdexcept>

constexpr int widgets_n = 30;


struct UiQuadMem {
    glm::vec2 pos;
    glm::vec2 edges;
    glm::vec4 color;
};

PersistantVBO<widgets_n, UiQuadMem> widget_vbo;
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

    int stride = sizeof(UiQuadMem);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadMem, pos)
    );

    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadMem, edges)
    );

    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    glVertexAttribPointer(
        2, 4, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadMem, color)
    );

    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    glBindVertexArray(0);
}


void draw_widgets() {

    if (widget_size == 0) return;

    glUseProgram(widget_program);
    glBindVertexArray(widget_vao);

    projec = glm::ortho(0.0f, winwidth, 0.0f, winheight);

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


struct UiQuad {

    int indx = -1;

    UiQuad() {}

    UiQuad(UiQuadMem recb) {

        if (widget_size >= widgets_n) {
            throw std::length_error("INCREASE : widgets_n");
        }

        indx = widget_size;

        widget_vbo.data[widget_size] = recb;
        widget_size++;
        dbg(indx);
        dbg_iter(Color(), 4);
    }

    glm::vec2& Pos() { return widget_vbo.data[indx].pos; }
    glm::vec2& Edges() { return widget_vbo.data[indx].edges; }
    glm::vec4& Color() { return widget_vbo.data[indx].color; }

    void changePos(glm::vec2 v) { Pos() = v; }
    void changeEdges(glm::vec2 v) { Edges() = v; }
    void changeColor(glm::vec4 v) { Color() = v; }

    virtual bool contains_cursor() {
        return bound(Pos(), uistate.mouse_pos, Pos() + Edges());
    }

    virtual void draw() {};

};


struct UiBorder {

    constexpr static int left = 0;
    constexpr static int top = 1;
    constexpr static int right = 2;
    constexpr static int bottom = 3;

    UiQuad sides[4];
    glm::vec2 corner;
    float border_len;
    UiBorder() {}

    void changePos(glm::vec2 pos) {

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                sides[2 * i + j].changePos(pos + (float)j * corner);

            }
        }
    }

    void changeBorderColor(glm::vec4 color ) {
        for (int i = 0; i < 4; i++) {
            sides[i].changeColor(color);
        }
    }


    UiBorder(glm::vec2 pos,glm::vec2 corner_, float border) {
        corner = corner_;
        border_len = border;

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                glm::vec2 side_edge = corner;
                side_edge[i] = border_len;
                side_edge *= 1 - 2 * j;

                sides[2*i + j] = UiQuad(
                    UiQuadMem{
                        pos + (float)j * corner,
                        side_edge,
                        glm::vec4(1.0f)
                    }

                );
            }
        }
    }
};


struct UiElement : UiQuad, UiBorder {
    
    UiElement() {}

    UiElement(UiQuadMem recb,float border = 1) :
        UiBorder(recb.pos, recb.edges, border),
        UiQuad(recb) {
    }

    void ChangePos(glm::vec2 pos) {
        UiQuad::changePos(pos);
        UiBorder::changePos(pos);
    }

};



struct Label : UiElement {

    std::string text;
    glm::vec4 text_clr;

    Label() {}

    Label(
        UiQuadMem recb,
        std::string str,
        glm::vec4 t_clr = glm::vec4(1)
    ) :
        UiElement(recb),
        text(str),
        text_clr(t_clr) {


        dbg(font_height);
    }


    void draw() {

        float scale = (Edges().y / 2) / 48;

        glm::vec2 text_pos =
            (Pos() + Edges() / 2.f) -
            scale * glm::vec2(render_len(text), font_height / 2) / 2.f;

        RenderText(text, text_pos.x, text_pos.y, scale, text_clr);
    }


};


struct Interactable {

    bool was_cursr_in = false;
    bool is_cursr_in = false;

    virtual void on_interaction() {}
    virtual void on_click() {}
    virtual void on_release() {}
    virtual bool contains_cursor() { return 0; }
    virtual void on_hover_enter() {}
    virtual void exit() {}

    virtual void update_interaction() {

        is_cursr_in = contains_cursor();

        dbg(is_cursr_in);

        if (is_cursr_in || was_cursr_in) {

            on_interaction();

            if (!was_cursr_in && is_cursr_in) {
                on_hover_enter();
            }

            else if (was_cursr_in && !is_cursr_in) {
                exit();
            }

            if (uistate.click) on_click();

        }
        was_cursr_in = is_cursr_in;

    }

};


constexpr glm::vec4 button_clr =
glm::vec4(0.2f, 0.6f, 1.f, 0.8f);

constexpr glm::vec4 button_clr_on =
glm::vec4(0.6f, 0.6f, 1.f, 0.8f);


#define INHERITANCE_BOILERPLATE(T1,T2) \
template<typename... Args> \
T1(Args... args) : T2(args...) {}\


struct Button : Interactable, Label {

    Button() {}
    
    template<typename... Args> 
    Button(Args... args) : Label(args...) {
        changeBorderColor(glm::vec4(0.7, 0.7, 0.7, 1));
    }

        virtual bool contains_cursor() {
        return Label::contains_cursor();
    }

    void on_hover_enter() {
        Color() = button_clr_on;
        changeBorderColor(glm::vec4(1));
    }

    void exit() {
        Color() = button_clr;
        changeBorderColor(glm::vec4(0.7, 0.7, 0.7, 1));

    }

    void on_click() {}

};


enum class SliderType : int {
    Verti, Hori
};




struct Slider : Interactable {

    UiElement back;
    UiQuad track;
    Button thumb;
    Label val_text;
    std::string var_name;
    float val = 0;

    static constexpr float track_thickness = 5;
    static constexpr float slider_thikness = 10 * track_thickness;

   

    SliderType type;

    Slider(std::string name ,glm::vec2 pos_, float len, SliderType type_) : type(type_) {
        var_name = name + " = ";
        bool v = static_cast<int>(type);

        glm::vec2 edge = v ?
            glm::vec2(len, track_thickness) :
            glm::vec2(track_thickness, len);


        float thumb_size = 4;

        glm::vec2 thumb_edge = thumb_size * glm::vec2(track_thickness) * (v ?
            glm::vec2(0.5, 1) :
            glm::vec2(1, 0.5));

        glm::vec2 offset(0, 0);
        v ? offset.x : offset.y = 10;

        glm::vec2 thumb_position = pos_;

        thumb_position.y -= (track_thickness/2 +thumb_edge.y / 4 );

        track = UiQuad(
            UiQuadMem{ pos_ - offset, edge + offset, button_clr }
        );

        thumb = Label(
            UiQuadMem{ thumb_position, thumb_edge, button_clr }, ""
        );

        constexpr float back_offset = 20;
        glm::vec2 back_edge(len + back_offset, slider_thikness);


        back = UiElement{
            UiQuadMem{
            pos_ - glm::vec2(back_offset) / 2.f,
            back_edge,
            glm::vec4(0) } };

        glm::vec2 value_pos;

        float value_offset = 4;

        value_pos.y = (back.Pos() + back.Edges()).y - value_offset;
        value_pos.x = track.Pos().x - value_offset;

        glm::vec2 value_edge = back.Edges() * glm::vec2(0.35, -0.35);

        val_text = Label(UiQuadMem{ value_pos,value_edge,button_clr_on }, var_name + "0");

    }

    void on_hover_enter() {
        thumb.on_hover_enter();
    }

    void exit() {
        thumb.exit();
    }

    bool contains_cursor() {

        dbg(thumb.contains_cursor(), track.contains_cursor());

        return (thumb.contains_cursor() || track.contains_cursor()) ||
            (was_cursr_in && uistate.mouse_on);

    }

    void on_interaction() {

        if (was_cursr_in && is_cursr_in && uistate.mouse_on) {
            float min = track.Pos().x;
            float max = min + track.Edges().x;
            
            glm::vec2 new_pos = thumb.Pos();
            new_pos.x = glm::clamp(uistate.mouse_pos.x, min, max);
            thumb.ChangePos(new_pos);

            val = (new_pos.x - min) / (max - min);
            dbg(val);

        }
    }

    void draw() {

        thumb.draw();
        track.draw();
        val_text.draw();
    }

};

std::vector<Button> buttons;
std::vector<Slider> sliders;


void UI_setup() {

    init_quad();
    init_font_face();
    init_character_textures();
    setup_text_program();

    setup_widgets();

    /*buttons.emplace_back(
        UiQuadMem{
            { 50.f, 50.f },
            { 200.f, 60.f },
            button_clr
        }, "Mouse Here");
        */

    sliders.emplace_back(
        "x",
        glm::vec2{ 600, 300 },
        300,
        SliderType::Hori
    );

    /*UiBorder({10.f, 600.f},
        { 50.f, 50.f },
        1);*/
}


void render_ui() {


    draw_widgets();

    for (auto& b : buttons) {
        b.draw();
    }

    for (auto& s : sliders) {
        s.draw();
    }

}


void update_ui() {

    for (auto& b : buttons) {
        b.update_interaction();
    }

    for (auto& s : sliders) {
        s.update_interaction();
    }

}