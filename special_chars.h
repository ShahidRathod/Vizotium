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

    Character& sqrt_glphy = Characters[UNI_SQRT[0]];
    glm::vec2 scale = { 0.9,1.5 };

    if (i != 0 && i!=-1) {

        int extra_advance = int(text.iter.scale * (sqrt_glphy.Size.x + 5));
        text.text_glyph(i - 1).Advance += (extra_advance << 6);

    }

    UiQuadData chr_span = text.iter.text_span(i, j);

    //add_test_frame(chr_span);

    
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

    SpclChar line = make_line(line_pos, line_len, chr_span.edges.y,text.text_clr);
    line.scale.x *= (1 + scaled_offset / 2);

    math_symbols.push_back(line);

}

void script(TextField& text, int i, char32_t c,bool top) {


    unsigned int base_advance = text.real_glyph(i).Advance;
    unsigned int& advance = text.text_glyph(i).Advance;

    UiQuadData span = text.iter.text_span(i, i + 1);
    Character chr = Characters[c];

    span.edges.x = text.iter.scale * (base_advance >> 6);

    auto scale = glm::vec2(0.5) * text.iter.scale;
   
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

    math_symbols.push_back(script);

}

void subscript(TextField& text,int i , char32_t c) {
    script(text,i,c,false);
}

void superscript(TextField& text, int i, char32_t c) {
    script(text, i, c, true);
}

TextField divide(TextField numr,std::u32string denom_str,float gap) {

    float text_scale = numr.iter.scale;
    float d_len = render_length_x(denom_str) * text_scale;
    float d_height = font_height * text_scale;

    TextField denom = {
        { { 0,0 },{ d_len,d_height },{} },
        denom_str,
        numr.text_clr };


    UiQuadData span = numr.iter.text_span();

    add_test_frame(span);
    float gap_px = (gap + 0.5) * span.edges.y;
    glm::vec2 line_pos = span.pos;
    line_pos.y -= gap_px;
    
    glm::vec2 demon_pos = line_pos;
    demon_pos.y -=  d_height;
    denom.changePos(demon_pos);


    bool n_longer = 0;
    if (span.edges.x > d_len) n_longer = 1;
    float line_len = n_longer ? span.edges.x : d_len;

    SpclChar line = make_line(line_pos, line_len, span.edges.y, numr.text_clr);

    TextField& shift = (n_longer ? denom : numr);
    glm::vec2 shift_pos = shift.iter.pos;
    shift_pos.x += (line_len - shift.iter.edges.x) / 2;
    shift.changePos(shift_pos);

    stretch_line_x(line, 0.1);

    math_symbols.push_back(line);
    return denom;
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

