#pragma once

#include "unicode_chars.h"
#include "textrender.h"
#include "TextField.h"


struct SpclChar {

    Character chr;
    glm::vec2 pos;
    glm::vec2 scale;
    glm::vec4 color;

    glm::vec2 edge() {
        return glm::vec2(chr.Size) * scale;
    }
};


std::vector<SpclChar> math_symbols;
// math symbols texture position and with and height are controlled manually 
// the position and edges with the texture is rendered is tpos and tedges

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

SpclChar make_line(glm::vec2 pos,float len,float txt_scale,glm::vec4 color) {

    Character line = Characters[UNI_HLINE[0]];
    glm::vec2 scale = glm::vec2(len / line.Size.x, 6 * txt_scale / line.Size.y);

    return {
        line ,
        pos,
       scale,
        color
    };

}

void hat(TextField& text,int i) {

    UiQuadData chr_span = text.iter.text_span(i, i + 1);

    //add_test_frame(chr_span);
    glm::vec2 pos = chr_span.pos + chr_span.edges * glm::vec2(0.25, 1.1);

    Character ch = Characters[UNI_HAT[0]];
    math_symbols.emplace_back(
        ch,
        pos,
        glm::vec2(text.iter.scale),
        text.text_clr);
   
}


void sqrt(TextField& text,int i =-1, int j=-1) {

    UiQuadData chr_span = text.iter.text_span(i, j);
   
    //add_test_frame(chr_span);
   
    Character& sqrt_glphy = Characters[UNI_SQRT[0]];

    glm::vec2 scale = { 0.9,1.5 };
    scale *= chr_span.edges.y / glm::vec2(sqrt_glphy.Size);
    glm::vec2 pos = chr_span.pos;


    SpclChar sqrt = {
        sqrt_glphy,
        pos,
        scale,
        text.text_clr };
    
    sqrt.pos.x -= sqrt.edge().x;
    math_symbols.push_back(sqrt);


    float scaled_offset = 0.2;
    glm::vec2 line_pos = sqrt.pos + sqrt.edge() * glm::vec2(1-scaled_offset, 0.9);

    float line_len = chr_span.edges.x;


    float gap = 2 * text.iter.scale * 0;

    SpclChar line = make_line(line_pos, line_len, text.iter.scale,text.text_clr);
    line.scale.x *= (1 + scaled_offset / 2);

    math_symbols.push_back(line);


}


void draw_math_symbls() {

    initiate_texture_program(0);

    for (auto& ms : math_symbols) {
        uplaod_text_color(ms.color);
        draw_texture(
            ms.pos,
            ms.edge(),
            ms.chr.TextureID
        );
    }
}

