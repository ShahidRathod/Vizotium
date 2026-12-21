#pragma once

#include "unicode_chars.h"
#include "textrender.h"
#include "TextField.h"

std::vector <TextField> math_symbls;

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

TextField make_line(glm::vec2 pos, float width, float scale, glm::vec4 color) {

    TextField line{
        UiQuadData{ pos, { width, 1 }, color },
        UNI_HLINE,
        color
    };

    line.iter.scale = scale;

    Character& glyph = line.iter.chrs_glyph[0];
    glyph.Bearing = {};
    glyph.Size.x = std::max(1, int(std::ceil(width / scale)));
    glyph.Advance = static_cast<unsigned int>(glyph.Size.x) << 6;

    float drawn_w = glyph.Size.x * scale;
    float drawn_h = glyph.Size.y * scale;

    line.iter.tpos = pos;
    line.field = UiQuadData{
        { pos.x, pos.y - drawn_h },
        { drawn_w, drawn_h },
        color
    };

    return line;
}

void hat(TextField& text,int i) {

    UiQuadData chr_span = text.iter.text_span(i, i + 1);

    float h = chr_span.edges.y;

    chr_span = scale_quad(2.5, chr_span);
    chr_span.pos.y -= chr_span.edges.y/4;
    chr_span.edges.y *= 1.5;

    add_test_frame(chr_span);
    TextField hat = TextField{ chr_span, UNI_HAT ,text.text_clr };

    add_test_frame(hat.iter.text_span());
    math_symbls.push_back(hat);

}

void sqrt(TextField& text,int i =-1, int j=-1) {

    UiQuadData chr_span = text.iter.text_span(i, j);
   
    add_test_frame(chr_span);
  

    TextField sqrt = TextField{ chr_span, UNI_SQRT  ,text.text_clr };
    Character& sqrt_glphy = sqrt.iter.chrs_glyph[0];
    glm::vec2 size_scale = { 2,3 };
    sqrt_glphy.Size *= size_scale;

    sqrt.iter.tpos = chr_span.pos;
   
    sqrt.iter.tpos.x -= sqrt_glphy.Size.x * sqrt.iter.scale;
    sqrt.iter.tpos.y += (sqrt_glphy.Size.y - 30) * sqrt.iter.scale;
    sqrt.iter.chrs_glyph[0].Bearing = {};


    const float overlap = 2.5;

    // Start slightly left of sqrt's right edge so the line touches it.
    TextField line = make_line(
        { chr_span.pos.x - overlap, sqrt.iter.tpos.y },
        chr_span.edges.x + overlap,
        sqrt.iter.scale,
        text.text_clr
    );

    add_test_frame(sqrt.iter.text_span());
    add_test_frame(line.iter.text_span());

    math_symbls.push_back(sqrt);
    math_symbls.push_back(line);




}


TextField denominator(
    TextField& numerator,
   const char* demonstr,
    float gap = -1.f) {

    std::string demonstr8(demonstr);
    std::u32string denominator_text;


    utf8::utf8to32(
        demonstr8.begin(), demonstr8.end(),
        std::back_inserter(denominator_text));

    const float scale = numerator.iter.scale;

    UiQuadData num_span = numerator.iter.text_span();
    float center_x = num_span.pos.x + num_span.edges.x * 0.5f;

    // Gap between numerator and line stays fixed.
    float numerator_gap = font_height * scale * 0.15f;

    if (gap < 0.f)
        gap = font_height * scale * 0.15f;

    float denom_width = render_length_x(denominator_text) * scale;
    float line_width = 1.3 * std::max(num_span.edges.x, denom_width);
    float line_top = num_span.pos.y - numerator_gap;

    // Division line.
    TextField line = make_line(
        { 0.f, line_top },
        line_width,
        scale,
        numerator.text_clr
    );

    float line_left = center_x - line.field.edges.x * 0.5f;
    line.iter.tpos.x = line_left;
    line.field.pos.x = line_left;
    line.field.color = numerator.field.color;

    float denom_top = line_top - line.field.edges.y - gap;

    math_symbls.push_back(line);

    // Denominator positioned under the line, centered with the numerator span.
    float field_h = scale * font_height / 0.9f;
    float field_w = std::max(1.f, denom_width / 0.85f);

    TextField denom{
        UiQuadData{
            { center_x - field_w * 0.5f, 0.f },
            { field_w, field_h },
            numerator.field.color
        },
        denominator_text,
        numerator.text_clr
    };

    denom.iter.scale = scale;
    denom.iter.tpos.x = center_x - denom_width * 0.5f;

    UiQuadData denom_span = denom.iter.text_span();
    float dy = denom_top - (denom_span.pos.y + denom_span.edges.y);
    denom.iter.tpos.y += dy;
    denom.field.pos.y += dy;

    return denom;
}

void make_script(char32_t c, TextField& text, int k, bool top) {

    if (k < 0 || k >= int(text.iter.chrs_glyph.size()))
        return;

    const float script_scale = 0.9f;

    UiQuadData span = text.iter.text_span(k, k + 1);
    glm::vec2 edges = span.edges * script_scale;

    // Reserve horizontal space for the script after the base character.
    Character& base_glyph = text.iter.chrs_glyph[k];
    int extra_px = std::max(1, int(std::ceil(edges.x / text.iter.scale)));
    base_glyph.Advance += static_cast<unsigned int>(extra_px) << 6;

    float extra = extra_px * text.iter.scale;

    // Keep the expanded text centered and move the base span with it.
    text.iter.tpos.x -= extra * 0.5f;
    span.pos.x -= extra * 0.5f;

    glm::vec2 pos = {
        span.pos.x + span.edges.x*0.85,                 // right of base character
        top
            ? span.pos.y + span.edges.y - edges.y  // superscript stays at top
            : span.pos.y - edges.y * 0.25f         // subscript sits lower
    };

    TextField script{
        UiQuadData{ pos, edges, text.text_clr },
        std::u32string(1, c),
        text.text_clr
    };

    math_symbls.push_back(script);
}

void subscript(char32_t c, TextField& text, int k) {
    make_script(c, text, k, false);
}

void superscript(char32_t c, TextField& text, int k) {
    make_script(c, text, k, true);
}

void draw_math_symbls() {
    for (auto& ms : math_symbls) {
        ms.draw();
    }
}
