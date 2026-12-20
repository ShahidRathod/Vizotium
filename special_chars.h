#pragma once

#include "unicode_chars.h"
#include "textrender.h"
#include "TextField.h"



struct SpclChar {
    Character chr;
    UiQuadData tex_quad;

};


std::vector <SpclChar> spcl_text;

void add_test_frame(UiQuadData& test);

TextField single_char(char32_t c,glm::vec2 pos,float scale) {
    Character ch = Characters[c];
    std::u32string text;
    text.push_back(c);
    return TextField{ { pos ,glm::vec2(ch.Size.x,ch.Size.y) * scale,{} },text };
}


TextField hat(TextField& text) {

    Character ch = Characters[text.text32[0]];
    Character hat_ch = Characters[UNI_HAT[0]];
    UiQuadData fl = text.field;

    fl.pos.y += ch.Size.y * 0.15;
    TextField res{ fl,UNI_HAT
        ,text.text_clr };

    return res;
}


struct MathTextField {
    std::vector <TextField> texts;

    void draw() {
        for (auto& t : texts) {
            t.draw();
        }
    }
};




