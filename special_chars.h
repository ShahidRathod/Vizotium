#pragma once

#include "unicode_chars.h"
#include "textrender.h"
#include "TextField.h"

std::vector <TextField> math_symbls;

// math symbols texture position and with and height are controlled manually 
// the position and edges with the texture is rendered is tpos and tedges

void add_test_frame(UiQuadData test);


void hat(TextField& text,int i) {

    UiQuadData chr_span = text.iter.text_span(i, i + 1); 
    add_test_frame(chr_span);

    TextField hat = TextField{ chr_span, UNI_HAT ,text.text_clr };

    Character& hat_glyph = hat.iter.chrs_glyph[0];
    hat_glyph.Bearing = {};
    hat_glyph.Size.x = chr_span.edges.x;
    hat.iter.tpos = chr_span.pos;
    hat.iter.tpos.y = (chr_span.pos.y + chr_span.edges.y + hat_glyph.Size.y);

    add_test_frame({ chr_span.pos,chr_span.edges ,{} });
    add_test_frame(hat.iter.text_span());
    math_symbls.push_back(hat);

}


void draw_math_symbls() {
    initiate_texture_program(0);
    for (auto& ms : math_symbls) {
        uplaod_text_color(ms.text_clr);

    }
}
