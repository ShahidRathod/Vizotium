#pragma once

#include "pch.h"
#include "helpers.h"
#include "utils.h"

constexpr int widgets_n = 500;

inline glm::vec2 intercep(glm::vec2 v, int i) {
    glm::vec2 res = {};
    res[i] = v[i];
    return res;
}

inline glm::vec2 xintercep(glm::vec2 v) {
    return intercep(v, 0);
}

inline glm::vec2 yintercep(glm::vec2 v) {
    return intercep(v, 1);
}


struct UiQuadData {
    glm::vec2 pos = VEC(0, 2);
    glm::vec2 edges = VEC(0, 3);
    glm::vec4 color = VEC(0, 4);

    bool contains_cursor() {
        return UIbound(pos, uistate.mouse_pos, top_right());
    }


    void changePos(glm::vec2 v) { pos = v; }
    void changeEdges(glm::vec2 v) { edges = v; }
    void changeColor(glm::vec4 v) { color = v; }

    glm::vec2& Pos() { return pos; }
    glm::vec2& Edges() { return edges; }
    glm::vec4& Color() { return color; }

    glm::vec2 top_left() { return Pos() + yintercep(Edges()); }
    glm::vec2 top_right() { return Pos() + Edges(); }
    glm::vec2 bottom_left() { return Pos() + xintercep(Edges()); }

    void give_corner(glm::vec2* c) {
        c[0] = Pos();
        c[1] = top_left();
        c[2] = top_right();
        c[3] = bottom_left();
    }


    void re_scale(glm::vec2 sc) {
        
        glm::vec2 new_edges = edges * sc;
        glm::vec2 inc = new_edges - edges;
        pos -= inc / 2.f;

        edges = new_edges;

    }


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
            //dbg_iter_sz(free_widgets);

            dbg(indx);


            return;
        }

        if (widget_size >= widgets_n) {
            throw std::length_error("INCREASE : widgets_n");
        }

        indx = widget_size;
        widget_vbo.data[indx] = recb;
        data_cpy = recb;
        dbg(indx);

        widget_size++;

    }

    UiQuad(UiQuadData recb) {
        alloc_widget(recb);
    }

    UiQuadData& Data() {
        return is_active ?
            widget_vbo.data[indx] :
            data_cpy;
    }

    glm::vec2& Pos() { return Data().pos; }
    glm::vec2& Edges() { return Data().edges; }
    glm::vec4& Color() { return Data().color; }

    glm::vec2 top_left() { return Data().top_left(); }
    glm::vec2 top_right() { return Data().top_right(); }
    glm::vec2 bottom_left() { return Data().bottom_left(); }

    void give_corner(glm::vec2* c) {
        Data().give_corner(c);
    }

    virtual void after_sacle_callback() {}
    
    void re_scale_quad(glm::vec2 x) {
        Data().re_scale(x);
        after_sacle_callback();

    }

    void re_scale_quad(float x) { 
        re_scale_quad(glm::vec2(x)); 
    }

 
    void changePos(glm::vec2 v) { Pos() = v; }
    void changeEdges(glm::vec2 v) { Edges() = v; }
    void changeColor(glm::vec4 v) { Color() = v; }


    virtual bool contains_cursor() {

        if (!is_active) return false;
        return Data().contains_cursor();
    }

    void Erase() {
        
        if (indx < 0) return;

        set_active(true);
        Data() = {};

        int free_indx = indx;
        
        auto it = std::lower_bound(
            free_widgets.begin(),
            free_widgets.end(),
            indx, std::greater<int>());


        free_widgets.insert(it, free_indx);

        dbg(free_indx);
        //indx = -1;
    }

    virtual void draw() {};

};




// Draws a colored box and its four border sides. Text lives in a separate
// TextField, so a frame can exist without any text.




struct UiBorder {

    constexpr static int left = 0;
    constexpr static int top = 1;
    constexpr static int right = 2;
    constexpr static int bottom = 3;


    std::array<UiQuad, 4>sides;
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
        UiQuadData quad{ pos, corner, glm::vec4(0) };

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                glm::vec2 side_edge = corner;
                side_edge[i] = border_len;
                side_edge *= 1 - 2 * j;

                sides[2 * i + j].Pos() = j ? quad.top_right() : quad.Pos();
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
        set_active_all(sides, v);
    }

    void Erase() {
        Erase_all(sides);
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



