#include "pch.h"

#include "UIElements.h"

std::vector<Button> buttons;
std::vector<Slider> sliders;
std::vector<OptimizerPanel> optimizer_panels;

TextInput input;
ColorSlider clr_select;

UiQuadData d;

std::vector<TextField> stress_texts;

/*TextField testhat;
TextField s_char;
TextField span_test;
UiQuadData span_test_qaud;
*/

UIFrame test_frame;

void add_test_frame(UiQuadData quad) {

    //UiQuadData test_quad = test.field;
    //quad.color = button_clr;
    test_frame = UIFrame{ quad };

}

void UI_setup() {

    init_quad();
    init_font_face();
    init_character_textures();
    setup_text_program();
    setup_widgets();

    /*buttons.emplace_back(
        UiQuadData{
            { 0.f, 0.f },
            { 200.f, 60.f },
            button_clr
        }, "Mouse Here");
      */

    sliders.emplace_back(
        "x",
        glm::vec2{ 600, 300 },
        300
    );

    optimizer_panels.emplace_back(
        glm::vec3{ 200, 100, 0 },
        60,
        OptimizerType::Plain
    );

      /*UiBorder({10.f, 600.f},
          { 50.f, 50.f },
          1);*/

    UiQuadData d = UiQuadData{ { 200, 200 },{ 200, 100 },{ 1, 0, 0, 1 } };

    // UiQuad q{ d }; red patch made for border testing

    constexpr int h = 4;
    constexpr int v = 2;

    Ratio r = Ratio{ 2, 1 } * 2;

    dbg_iter(r.values, r.values.size());

    Layout k1(Ratio{ 1, 1, 2, 2 }, r, d);


    /*for (int i = 0; i<8; i++)
    {
        UiQuadData res = k1.iterate();
        dbg_iter_multi((float*)&res, 4, 2);
        UiBorder(res.pos, res.edges, 2);

    }*/

    /*UiQuadData res;

    res = k1.get_to(3, 0);
    UiBorder(res.pos, res.edges, 2);


    res = k1.iterate_n(3);
    UiBorder(res.pos, res.edges, 2);
    */

    clr_select = ColorSlider{ UiQuadData{ { 400,400 },{ 250,30 },glm::vec4(0) } };

    input = TextInput(UiQuadData{ { 0, 0 },{ 300, 50 }, button_clr }, "text");

    input.changeText(UNI_SQRT "g" UNI_HAT UNI_HLINE UNI_HLINE UNI_SUB_T UNI_SUM);
    input.draw();
    

    // ===================== MATH STRESS SCENE =====================
    // Everything below is observation-only: each row stresses one helper
    // with different text lengths and field sizes.

    stress_texts.clear();
    math_symbols.clear();

    auto add = [&](TextField f) {
        stress_texts.push_back(f);
    };

    auto add_divide = [&](TextField f, std::u32string denom, float gap) {
        stress_texts.push_back(f);
        stress_texts.push_back(divide(f, denom, gap));
    };

    // --- Row A: hats on single chars, mid, last, and long text ---
    { TextField f{ { { 30, 620 }, { 80, 70 } }, "m" };
      hat(f, 0); add(f); }

    { TextField f{ { { 140, 620 }, { 140, 70 } }, "ab" };
      hat(f, 1); add(f); }

    { TextField f{ { { 310, 620 }, { 220, 70 } }, "hello" };
      hat(f, 0); hat(f, 4); add(f); }

    { TextField f{ { { 560, 620 }, { 260, 70 } }, "vizotium" };
      hat(f, 3); add(f); }

    { TextField f{ { { 850, 620 }, { 300, 70 } }, "x y z" };
      hat(f, 0); hat(f, 2); hat(f, 4); add(f); }

    // --- Row B: sub/superscripts on first/middle/last, stacked, unicode ---
    { TextField f{ { { 30, 485 }, { 90, 70 } }, "m" };
      subscript(f, 0, 't'); superscript(f, 0, '2'); add(f); }

    { TextField f{ { { 150, 485 }, { 160, 70 } }, "xyz" };
      subscript(f, 0, 'a'); superscript(f, 2, 'b'); add(f); }

    { TextField f{ { { 340, 485 }, { 200, 70 } }, "hello" };
      subscript(f, 2, 't'); superscript(f, 2, '3'); add(f); }

    { TextField f{ { { 570, 485 }, { 240, 70 } }, UNI_PI "r" UNI_THETA };
      superscript(f, 0, '2'); subscript(f, 2, 'x'); add(f); }

    { TextField f{ { { 840, 485 }, { 220, 70 } }, "Ab12" };
      superscript(f, 0, '2'); subscript(f, 1, 'n'); add(f); }

    // --- Row C: sqrt over single char, partial ranges, full range ---
    { TextField f{ { { 50, 350 }, { 90, 70 } }, "m" };
      sqrt(f, 0); add(f); }

    { TextField f{ { { 170, 350 }, { 220, 70 } }, "abcdef" };
      sqrt(f, 0, 3); add(f); }

    { TextField f{ { { 420, 350 }, { 220, 70 } }, "abcdef" };
      sqrt(f, 3, 6); add(f); }

    { TextField f{ { { 670, 350 }, { 240, 70 } }, "abcdef" };
      sqrt(f, 1, 5); add(f); }

    { TextField f{ { { 940, 350 }, { 300, 70 } }, "long text" };
      sqrt(f); add(f); }

    // --- Row D: divide with short/long denominators and different gaps ---
    add_divide(TextField{ { { 50, 215 }, { 120, 70 } }, "1" }, U"2", 0.f);

    add_divide(TextField{ { { 210, 215 }, { 180, 70 } }, "hello" }, U"world", 0.3f);

    add_divide(TextField{ { { 430, 215 }, { 220, 70 } }, "x" }, U"longer", 0.1f);

    add_divide(TextField{ { { 700, 215 }, { 240, 70 } }, "numerator" }, U"d", 0.8f);

    add_divide(TextField{ { { 980, 215 }, { 220, 70 } }, UNI_SUM "i" }, U"n", 0.5f);

    // --- Row E: combinations and edge cases ---
    { TextField f{ { { 40, 60 }, { 200, 55 } }, "x" };
      superscript(f, 0, '2'); sqrt(f, 0, 1); add(f); }

    { TextField f{ { { 290, 60 }, { 240, 55 } }, "abc" };
      hat(f, 1); subscript(f, 1, 't'); sqrt(f, 0, 3); add(f); }

    { TextField f{ { { 580, 60 }, { 70, 40 } }, "ab" };
      sqrt(f, 0, 2); add(f); }

    { TextField f{ { { 720, 60 }, { 300, 55 } }, "wide field text" };
      hat(f, 0); superscript(f, 5, '2'); add(f); }

    { TextField f{ { { 1060, 60 }, { 180, 55 } }, "q" };
      hat(f, 0); subscript(f, 0, 't'); superscript(f, 0, '2');
      sqrt(f, 0, 1); add(f); }
}



void render_ui() {
   

    clr_select.draw();


    draw_widgets();

    for (auto& t : stress_texts)
        t.draw();

    draw_math_symbls();
    for (auto& b : buttons) {
        b.draw();
    }

    for (auto& s : sliders) {
        s.draw();
    }

    for (auto& p : optimizer_panels) {
        p.draw();
    }

    input.draw();

}

void update_ui() {

    /*dbg_iter_multi((float*)&d, 4, 2);
    auto button_data = buttons[0].Data();
    dbg_iter_multi((float*)&button_data, 4, 2);
    */

    for (auto& b : buttons) {
        b.update_interaction();
    }

    for (auto& s : sliders) {

        dbg_iter(s.back.Color(), 4);
        s.update_interaction();
    }

    for (auto& p : optimizer_panels) {

        p.update_interaction();

        for (int i = 0; i < 4; i++)
        {
           /* dbg(i);
            say(\n);
            dbg_iter(p.buttons[i].on_color, 4);
            dbg_iter(p.buttons[i].off_color, 4);
            dbg_iter(p.buttons[i].border_off_clr, 4);
            dbg_iter(p.buttons[i].border_on_clr, 4);
            */
            UiQuadData data = p.buttons[i].Data();

            //dbg_iter(data.color, 4);
            for (int k = 0; k < 4; k++)
            {
                UiQuadData side_data = p.buttons[i].sides[k].Data();

                //dbg_iter(side_data.color, 4);
            }

        }

        //say(\n\n);

    }

    input.update_interaction();

    clr_select.update_interaction();
}
