#pragma once

#include "pch.h"


constexpr int widgets_n = 500;


struct UiQuadData {
    glm::vec2 pos = VEC(0, 2);
    glm::vec2 edges = VEC(0, 3);
    glm::vec4 color = VEC(0, 4);

    bool contains_cursor() {
        return bound(pos, uistate.mouse_pos, pos + edges);
    }


    void changePos(glm::vec2 v) { pos = v; }
    void changeEdges(glm::vec2 v) { edges = v; }
    void changeColor(glm::vec4 v) { color = v; }

    glm::vec2& Pos() { return pos; }
    glm::vec2& Edges() { return edges; }
    glm::vec4& Color() { return color; }


};

extern PersistantVBO<widgets_n, UiQuadData> widget_vbo;
extern int widget_size;

extern GLuint widget_vao;
extern GLuint widget_program;
extern GLuint WprojectionLoc;


void setup_widgets();
void draw_widgets();



struct Composable {
    virtual ~Composable() = default;

    virtual void changePos(glm::vec2) {}
    virtual void changeEdges(glm::vec2) {}
    virtual void changeColor(glm::vec4) {}
    virtual void disable() {}
    virtual void enable() {}
    virtual void Erase() {}
    virtual void draw() {}
};


template <typename... Elems>
struct ComposeElement : Elems... {
    ComposeElement() = default;

    ComposeElement(Elems... elems) : Elems(std::move(elems))... {}

    void changePos(glm::vec2 pos) override {
        (Elems::changePos(pos), ...);
    }

    void changeEdges(glm::vec2 edges) override {
        (Elems::changeEdges(edges), ...);
    }

    void changeColor(glm::vec4 color) override {
        (Elems::changeColor(color), ...);
    }

    void disable() override {
        (Elems::disable(), ...);
    }

    void enable() override {
        (Elems::enable(), ...);
    }

    void Erase() override {
        (Elems::Erase(), ...);
    }

    void draw() override {
        (Elems::draw(), ...);
    }
};


struct UiQuad : virtual Composable {

    int indx = -1;
    UiQuadData data_cpy;
    bool is_active  = true;
    inline static std::vector <int> free_widgets;

    UiQuad() {

    }

    void disable() override {
        if (is_active) {
            data_cpy = Data();
            Data() = {
               glm::vec2(0),
               glm::vec2(0), //postion and edges and color collapsed to zero 
               glm::vec4(0) };

            is_active = false;
           
        }
    }

    void enable() override {
        if (!is_active) {
            is_active = true; // Data()'s return& depends on is_active 
            Data() = data_cpy;
        }
    }

    void alloc_widget(UiQuadData recb) {

        if (!free_widgets.empty()) {
            indx = free_widgets.back();
            free_widgets.pop_back();
            widget_vbo.data[indx] = recb;
            dbg(indx);
            return;
        }

        if (widget_size + 1 >= widgets_n) {
            throw std::length_error("INCREASE : widgets_n");
        }

        widget_size++;
        indx = widget_size;
        widget_vbo.data[indx] = recb;
        dbg(indx);
    }

    UiQuad(UiQuadData recb) {

        alloc_widget(recb);
        //dbg_iter(Color(), 4);

    }

    UiQuadData& Data() {
        return is_active ?
            widget_vbo.data[indx] :
            data_cpy;
    }

    glm::vec2& Pos() { return Data().pos; }
    glm::vec2& Edges() { return Data().edges; }
    glm::vec4& Color() { return Data().color; }

    void changePos(glm::vec2 v) override { Pos() = v; }
    void changeEdges(glm::vec2 v) override { Edges() = v; }
    void changeColor(glm::vec4 v) override { Color() = v; }


    virtual bool contains_cursor() {
        return Data().contains_cursor();
    }

    void Erase() override {
        if (indx <= 0) return;

        enable();
        Data() = {};
        free_widgets.push_back(indx);
        indx = -1;
    }


    void draw() override {};

   /* ~UiQuad() {
       /* enable();
        Data() = {};
        
    }*/

};


struct UiBorder : virtual Composable {

    constexpr static int left = 0;
    constexpr static int top = 1;
    constexpr static int right = 2;
    constexpr static int bottom = 3;


    UiQuad sides[4];
    glm::vec2 corner;
    float border_len;
    glm::vec2 pos;
    UiBorder() {}



    void changeBorderColor(glm::vec4 color) {
        for (int i = 0; i < 4; i++) {
            sides[i].changeColor(color);
        }
    }

    void init_sides() {
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                glm::vec2 side_edge = corner;
                side_edge[i] = border_len;
                side_edge *= 1 - 2 * j;

                sides[2 * i + j].Pos() = pos + (float)j * corner;
                sides[2 * i + j].Edges() = side_edge;

            }
        }
    }

    void changePos(glm::vec2 new_pos) override {
        pos = new_pos;
        init_sides();
    }

    void changeEdges(glm::vec2 new_edge) override {
        corner = new_edge;
        init_sides();
    }

    void disable() override {
        
        for (int i = 0; i < 4; i++)
        {
            sides[i].disable();
        }
    }

    void enable() override {

        for (int i = 0; i < 4; i++)
        {
            sides[i].enable();
        }
    }

    void Erase() override {
        for (int i = 0; i < 4; i++)
        {
            sides[i].Erase();
        }
    }

    UiBorder(glm::vec2 pos_, glm::vec2 corner_, float border) {
        pos = pos_;
        corner = corner_;
        border_len = border;

        for (int i = 0; i < 4; i++)
        {
            sides[i] = UiQuadData{ glm::vec2(0),glm::vec2(0),glm::vec4(1) };
        }

        init_sides();
    }
};



template <typename T>
bool clicked(T& elem) {
    return elem.contains_cursor() && uistate.click;
}

template< typename T>
void translate(T& elem,glm::vec2 t) {
    elem.changePos(elem.Pos() + t);
}

template< typename T>
void translate_x(T& elem, float x) {
    translate(elem, glm::vec2{ x,0 });
}

template< typename T>
void translate_y(T& elem, float y) {
    translate(elem, glm::vec2{ 0,y });
}

// Draws a colored box and its four border sides. Text lives in a separate
// TextField, so a frame can exist without any text.

