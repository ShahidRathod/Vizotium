#pragma once

#include "pch.h"


constexpr int widgets_n = 500;


struct UiQuadData {
    glm::vec2 pos = VEC(0, 2);
    glm::vec2 edges = VEC(0, 3);
    glm::vec4 color = VEC(0, 4);

    bool contains_cursor() {
        return UIbound(pos, uistate.mouse_pos, pos + edges);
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



struct UiQuad {

    int indx = -1;
    UiQuadData data_cpy;
    bool is_active  = true;
    inline static std::vector <int> free_widgets;

    UiQuad() {

    }

   
    void set_active(bool v) {
        if (v == is_active) return;

        if (v) {
            is_active = true; // Data()'s return& depends on is_active
            Data() = data_cpy;
        }
        else {
            data_cpy = Data();
            Data() = {
               glm::vec2(0),
               glm::vec2(0), //postion and edges and color collapsed to zero
               glm::vec4(0) };

            is_active = false;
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

    void changePos(glm::vec2 v) { Pos() = v; }
    void changeEdges(glm::vec2 v) { Edges() = v; }
    void changeColor(glm::vec4 v) { Color() = v; }


    virtual bool contains_cursor() {
        return Data().contains_cursor();
    }

    void Erase() {
        if (indx <= 0) return;

        set_active(true);
        Data() = {};
        free_widgets.push_back(indx);
        indx = -1;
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

    void changePos(glm::vec2 new_pos) {
        pos = new_pos;
        init_sides();
    }

    void changeEdges(glm::vec2 new_edge) {
        corner = new_edge;
        init_sides();
    }

    void set_active(bool v) {
        for (int i = 0; i < 4; i++)
        {
            sides[i].set_active(v);
        }
    }

    void Erase() {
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
    
    if (elem.contains_cursor() && uistate.click) {
        uistate.click = 0;
        return true;
    }

    return false;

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



template< typename T,int N>
void set_active_all(std::array<T,N>& elems,bool a) {
    for (auto& e : elems)
    {
        e.set_active(a);
    }
}

template< typename T, int N>
void draw(std::array<T, N>& elems) {
    for (auto& e : elems)
    {
        e.draw();
    }
}

template< typename T, int N>
void update_interaction(std::array<T, N>& elems) {
    for (auto& e : elems)
    {
        e.update_interaction();
    }
}




template<typename T>
static bool contains_cursor_all(T& elems, int& indx) {
    for (int i = 0; i < elems.size(); i++)
    {
        if (elems[i].contains_cursor()) {
            indx = i;
            return true;
        }
    }

    return false;
}




// Draws a colored box and its four border sides. Text lives in a separate
// TextField, so a frame can exist without any text.

