#pragma once

#include "pch.h"


constexpr int widgets_n = 100;


struct UiQuadData {
    glm::vec2 pos = VEC(0, 2);
    glm::vec2 edges = VEC(0, 3);
    glm::vec4 color = VEC(0, 4);

    bool contains_cursor() {
        return bound(pos, uistate.mouse_pos, pos + edges);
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

    UiQuad() {}

    UiQuad(UiQuadData recb) {

        if (widget_size >= widgets_n) {
            throw std::length_error("INCREASE : widgets_n");
        }

        indx = widget_size;

        widget_vbo.data[widget_size] = recb;
        widget_size++;
        dbg(indx);
        //dbg_iter(Color(), 4);

    }

    glm::vec2& Pos() { return widget_vbo.data[indx].pos; }
    glm::vec2& Edges() { return widget_vbo.data[indx].edges; }
    glm::vec4& Color() { return widget_vbo.data[indx].color; }

    void changePos(glm::vec2 v) { Pos() = v; }
    void changeEdges(glm::vec2 v) { Edges() = v; }
    void changeColor(glm::vec4 v) { Color() = v; }

    UiQuadData& Data() {
        return widget_vbo.data[indx];
    }

    virtual bool contains_cursor() {
        return Data().contains_cursor();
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

    void changeBorderColor(glm::vec4 color) {
        for (int i = 0; i < 4; i++) {
            sides[i].changeColor(color);
        }
    }


    void changePos(glm::vec2 pos) {

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                sides[2 * i + j].changePos(pos + (float)j * corner);

            }
        }
    }



    UiBorder(glm::vec2 pos, glm::vec2 corner_, float border) {

        corner = corner_;
        border_len = border;

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                glm::vec2 side_edge = corner;
                side_edge[i] = border_len;
                side_edge *= 1 - 2 * j;

                sides[2 * i + j] = UiQuad(
                    UiQuadData{
                        pos + (float)j * corner,
                        side_edge,
                        glm::vec4(1.0f)
                    }

                );
            }
        }
    }
};


// Draws a colored box and its four border sides. Text lives in a separate
// TextField, so a frame can exist without any text.
struct UIFrame : UiQuad, UiBorder {

    UIFrame() {}
  
    UIFrame(UiQuadData recb, float border = 1) :
        UiBorder(recb.pos, recb.edges, border),
        UiQuad(recb) {
    }

    void ChangePos(glm::vec2 pos) {
        UiQuad::changePos(pos);
        UiBorder::changePos(pos);
    }

};
