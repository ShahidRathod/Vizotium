#pragma once

#include "unicode_chars.h"
#include "textrender.h"
#include "TextField.h"


struct SpclChar {

    Character chr;
    glm::vec2 pos;
    glm::vec2 scale;
    glm::vec4 color;

    glm::vec2 edge() const {
        return glm::vec2(chr.Size) * scale;
    }
};


void add_test_frame(UiQuadData test);

UiQuadData scale_quad(float scale,UiQuadData quad) {
    UiQuadData res = quad;
    float h = quad.edges.y * (scale-1);
    float w = quad.edges.x * (scale - 1);

    glm::vec2 offset(h / 2, w / 2);
    res.pos -= offset / 2.f;
    res.edges += offset;
    return res;
}

SpclChar make_line(glm::vec2 pos,float len,float h ,glm::vec4 color) {

    Character line = Characters[UNI_HLINE[0]];
    glm::vec2 scale = glm::vec2(len / line.Size.x, h * 0.1 / line.Size.y);

    return {
        line ,
        pos,
       scale,
        color
    };

}

void stretch_line_x(SpclChar& line,float scale) {
    auto stretch = glm::vec2{ line.edge().x, 0 }* scale ;

    line.pos -= stretch / 2.f;
    line.scale *= (1 + scale);
}


struct MathSymbols {

    std::vector<SpclChar> symbols;
    bool is_active = true;

    void set_active(bool v) {
        is_active = v;
    }

    void clear() {
        symbols.clear();
    }

    void translate(glm::vec2 t) {
        for (auto& symbol : symbols)
            symbol.pos += t;
    }

    void hat(TextField& text,int i) {

        UiQuadData chr_span = text.iter.text_span(i, i + 1);

        //add_test_frame(chr_span);
        glm::vec2 pos = chr_span.pos + chr_span.edges * glm::vec2(0.25, 1.1);

        Character ch = Characters[UNI_HAT[0]];
        symbols.emplace_back(
            ch,
            pos,
            glm::vec2(text.iter.scale),
            text.text_clr);

    }


    void sqrt(TextField& text,int i =-1, int j=-1) {

        Character& sqrt_glphy = Characters[UNI_SQRT[0]];
        glm::vec2 scale = { 0.9,1.5 };

        if (i != 0 && i!=-1) {

            int extra_advance = int(text.iter.scale * (sqrt_glphy.Size.x + 5));
            text.text_glyph(i - 1).Advance += (extra_advance << 6);

        }

        UiQuadData chr_span = text.iter.text_span(i, j);

        scale *= chr_span.edges.y / glm::vec2(sqrt_glphy.Size);
        glm::vec2 pos = chr_span.pos;


        SpclChar sqrt = {
            sqrt_glphy,
            pos,
            scale,
            text.text_clr };

        sqrt.pos.x -= sqrt.edge().x;
        symbols.push_back(sqrt);


        float scaled_offset = 0.2;
        glm::vec2 line_pos = sqrt.pos + sqrt.edge() * glm::vec2(1-scaled_offset, 0.9);

        float line_len = chr_span.edges.x;


        float gap = 2 * text.iter.scale * 0;

        SpclChar line = make_line(line_pos, line_len, chr_span.edges.y,text.text_clr);
        line.scale.x *= (1 + scaled_offset / 2);

        symbols.push_back(line);

    }

    void script(TextField& text, int i, char32_t c,bool top) {


        unsigned int base_advance = text.real_glyph(i).Advance;
        unsigned int& advance = text.text_glyph(i).Advance;

        UiQuadData span = text.iter.text_span(i, i + 1);
        Character chr = Characters[c];

        span.edges.x = text.iter.scale * (base_advance >> 6);

        auto scale = glm::vec2(0.7) * text.iter.scale;

        glm::vec2 pos = span.pos;
        float scaled_offset = 0.15;
        float x_gap = 0.1;
        pos.x += span.edges.x * (1 + x_gap / 2);
        pos.y += span.edges.y *
            (top ? (1 - 2* scaled_offset) : -scaled_offset);

        SpclChar script = {
            chr,
            pos,
            scale,
            text.text_clr
        };

        int extra_advance = (1 + 2*x_gap)*script.edge().x / text.iter.scale;
        // inverse of advance is done here
       // nxt_txt_cursr.x += (ch.Advance >> 6) * scale
        extra_advance = extra_advance << 6;
        extra_advance += advance;

        if (advance < extra_advance) {
            advance = extra_advance;
        }

        symbols.push_back(script);

    }

    void subscript(TextField& text,int i , char32_t c) {
        script(text,i,c,false);
    }

    void superscript(TextField& text, int i, char32_t c) {
        script(text, i, c, true);
    }

    void divide(TextField& numr, TextField& denom, int start, int end) {

        UiQuadData nspan = numr.iter.text_span(start, end);
        UiQuadData dspan = denom.iter.text_span();

        //add_test_frame(nspan);
        //add_test_frame(dspan);


        float line_len = std::max(nspan.edges.x, dspan.edges.x);
        float center_x = nspan.pos.x + nspan.edges.x / 2.f;

        float gap = 10;
        float bar_y = nspan.pos.y - gap;
        glm::vec2 line_pos{ center_x - line_len / 2.f, bar_y };

        SpclChar line = make_line(line_pos, line_len, nspan.edges.y, numr.text_clr);

        stretch_line_x(line, 0.1f);
        symbols.push_back(line);

        glm::vec2 denom_edges = dspan.edges;
        denom_edges.y = denom.field.edges.y;

        glm::vec2 demon_pos(
            line_pos.x - denom_edges.x / 10,
            bar_y - denom_edges.y * (1 + 1 / 10));

        denom.changePos(demon_pos);

        denom.changeEdges(denom_edges);

    }

    void draw() {
        if (!is_active) return;

        initiate_texture_program(0);

        for (auto& ms : symbols) {

            uplaod_text_color(ms.color);
            draw_texture(
                ms.pos,
                ms.edge(),
                ms.chr.TextureID
            );
        }
    }

};

