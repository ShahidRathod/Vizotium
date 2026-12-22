#pragma once

#include "UIrender.h"
#include "textrender.h"



struct CharIter {

    glm::vec2 tpos;
    glm::vec2 tedge;
    float scale = 1;
    std::vector <Character> chrs_glyph;
    glm::vec2 pos, edges, txt_cusr;

    CharIter() {}

    CharIter(glm::vec2 pos, glm::vec2 edges, std::u32string& text) {


        for (auto& i : text)
            chrs_glyph.push_back(Characters[i]);

        tpos = pos + edges / 10.f;
        tedge = edges - edges / 10.f;
        scale = tedge.y / font_height;

        float rendr_len = render_length_x(text);
        float len = rendr_len * scale;

        if (len > tedge.x) {
            scale = tedge.x / rendr_len;
            len = rendr_len * scale;
        }

        tpos = pos + edges / 2.f - glm::vec2(len, font_height * scale / 2) / 2.f;
    }

    void iterate_char(CharMetric& metric, int i) {

        Character ch = chrs_glyph[i];
        float xpos = metric.txt_cursr.x + ch.Bearing.x * scale;
        float ypos = metric.txt_cursr.y - (ch.Size.y - ch.Bearing.y) * scale;

        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;

        glm::vec2 nxt_txt_cursr = (i == 0) ? tpos : metric.txt_cursr;
        nxt_txt_cursr.x += (ch.Advance >> 6) * scale;

        metric = {
            glm::vec2(xpos, ypos),
            glm::vec2(w, h),
            nxt_txt_cursr
        };
    }

    void draw(glm::vec4 color) {

        initiate_texture_program(0);
        uplaod_text_color(color);
        CharMetric metric;
        metric.txt_cursr = tpos;

        for (int i = 0; i < chrs_glyph.size(); i++) {

            iterate_char(metric, i);
            draw_char_texture(metric, chrs_glyph[i].TextureID);

        }

    }

    UiQuadData text_span(int st = -1, int end = -1) {

       
        if (st == -1) st = 0;
        if (end == -1) end = chrs_glyph.size();

        UiQuadData res;
        
        float up_bound = 0; // screen space loweest corrds;
        float& low_bound = res.pos.y;

        CharMetric metric;
        metric.txt_cursr = tpos;

        res.pos.x = metric.txt_cursr.x;

        for (int i = 0; i < end; i++) {

            iterate_char(metric, i);

            if (i >= st) {
                if (metric.pos.y < low_bound || i == st) {
                    low_bound = metric.pos.y;
                }

                float h = metric.pos.y + metric.edges.y;
                if (h > up_bound || i == st) {
                    up_bound = h;
                }
            }
            else {
                res.pos.x = metric.txt_cursr.x;
            }
        }

        res.edges.y = up_bound - low_bound;
        res.edges.x = metric.txt_cursr.x - res.pos.x;

        return res;
    }
};

struct TextField {
    std::u32string text32;
    glm::vec4 text_clr = glm::vec4(1);
    UiQuadData field; 

    CharIter iter;


    void init_render_spec() {

        iter = CharIter(field.pos, field.edges, text32);
    }

    TextField() {}

    static std::u32string to32(const std::string& str) {
        std::u32string out;
        utf8::utf8to32(str.begin(), str.end(), std::back_inserter(out));
        return out;
    }

    static std::string to8(const std::u32string& str) {
        std::string out;
        utf8::utf32to8(str.begin(), str.end(), std::back_inserter(out));
        return out;
    }

    TextField(
        UiQuadData recb,
        std::string str,
        glm::vec4 t_clr = glm::vec4(1)) :
        text32(to32(str)),
        text_clr(t_clr),
        field(recb) {

        init_render_spec();
    }

    TextField(
        UiQuadData recb,
        std::u32string str,
        glm::vec4 t_clr = glm::vec4(1)) :
        text32(std::move(str)),
        text_clr(t_clr),
        field(recb) {

        init_render_spec();
    }

    void draw() {

        iter.draw(text_clr);
    }

    void changeText(std::string str) {
        text32 = to32(str);
        init_render_spec();
    }

    void changeText(std::u32string str) {
        text32 = std::move(str);
        init_render_spec();

    }

    void changePos(glm::vec2 pos) {
        field.pos = pos;
        init_render_spec();

    }

    void changeEdges(glm::vec2 e) {
        field.edges = e;
        init_render_spec();

    }

};



