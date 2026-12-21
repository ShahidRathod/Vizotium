#pragma once

#include "unicode_chars.h"
#include "textrender.h"
#include "TextField.h"

std::vector <TextField> math_symbls;

void add_test_frame(UiQuadData& test);


TextField hat(TextField& text,int i) {
    UiQuadData chr_span = text.iter.text_span(i, i + 1);


}


void draw_math_symbls() {
    for (auto& ms : math_symbls) {
        ms.draw();
    }
}
