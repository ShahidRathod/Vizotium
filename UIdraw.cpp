#include "pch.h"

#include "UIElements.h"

std::vector<Button> buttons;
std::vector<Slider> sliders;
std::vector<OptimizerPanel> optimizer_panels;

TextInput input;
ColorSlider clr_select;

UiQuadData d;

std::vector<TextField> logo_texts;

UIFrame logo_panel;
UiQuad logo_halo;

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
    

    // ===================== VIZOTIUM LOGO =====================
    // Translucent label pinned to the top-right corner.

    logo_texts.clear();
    math_symbols.clear();

    const glm::vec4 accent = glm::vec4(0.35f, 0.80f, 1.00f, 1.f);
    const glm::vec4 word_clr = glm::vec4(0.95f, 0.97f, 1.00f, 1.f);

    UiQuadData panel = {
        { 1045, 620 }, { 205, 75 },
        glm::vec4(0.04f, 0.07f, 0.14f, 0.55f)
    };

    logo_halo = UiQuad{
        UiQuadData{
            panel.pos - glm::vec2(4.5f),
            panel.edges + glm::vec2(9.f),
            glm::vec4(0.25f, 0.65f, 1.f, 0.10f)
        }
    };

    logo_panel = UIFrame{ panel, 1.f };
    logo_panel.changeBorderColor(glm::vec4(0.35f, 0.80f, 1.00f, 0.85f));

    // Wordmark: accent hats over "o" and "u", plus stacked scripts after "m".
    TextField word{ { { 1058, 647 }, { 179, 38 } }, "Vizotium", word_clr };

    word.text_clr = accent;
    superscript(word, 7, U'2');
    subscript(word, 7, U'n');
    hat(word, 3);
    hat(word, 6);
    word.text_clr = word_clr;

    UiQuadData word_span = word.iter.text_span();

    math_symbols.push_back(make_line(
        { word_span.pos.x, word_span.pos.y - 4.f },
        word_span.edges.x,
        word_span.edges.y * 0.6f,
        accent));

    logo_texts.push_back(word);

    // Ornament row: Sigma with scripts, pi-hat r squared, sqrt(a^2 + b^2).
    TextField sigma{ { { 1058, 628 }, { 36, 22 } }, UNI_SUM, accent };
    superscript(sigma, 0, U'n');
    subscript(sigma, 0, U'i');
    logo_texts.push_back(sigma);

    TextField pi_tag{ { { 1105, 628 }, { 32, 22 } }, UNI_PI "r", accent };
    superscript(pi_tag, 1, U'2');
    hat(pi_tag, 0);
    logo_texts.push_back(pi_tag);

    TextField tag{ { { 1145, 628 }, { 92, 22 } }, "a + b", accent };
    superscript(tag, 0, U'2');
    superscript(tag, 4, U'2');
    sqrt(tag, 0, 5);
    logo_texts.push_back(tag);

}



void render_ui() {
   

    clr_select.draw();


    draw_widgets();

    for (auto& t : logo_texts)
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
