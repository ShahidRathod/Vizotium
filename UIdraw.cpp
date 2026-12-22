#include "pch.h"

#include "UIElements.h"

std::vector<Button> buttons;
std::vector<Slider> sliders;
std::vector<OptimizerPanel> optimizer_panels;

TextInput input;
ColorSlider clr_select;

UiQuadData d;

TextField test;
TextField demon;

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
    

    test = TextField{ { { 500,200 },{ 300,180 } },"hello vizotium" };

    hat(test, 0);
    
    subscript(test, 0, 't');
    superscript(test, 3, 't');
    
    sqrt(test, 0, 4);
    
    //add_test_frame(test.iter.text_span(0, 6));
    
    demon = divide(test, U"world", 0);

    /*
    test = TextField { { { 500,200 },{ 100,700}  },"hello" };
    demon = denominator(test, "world",10);

    superscript('2', test, 0);
    /*
    * 
    testhat = hat(s_char);
    UiQuadData span_test_qaud =
    { { 400,200 },{ 100,30 } , button_clr };

    span_test = TextField{ span_test_qaud,"span text" };
    //add_test_frame(s_char);

    add_test_frame(span_test_qaud);

    UiQuadData select_span = span_test.iter.text_span(4);
    select_span.color = button_clr_on;
    add_test_frame(select_span);
    */
}



void render_ui() {
   

    clr_select.draw();


    draw_widgets();

    test.draw();
    demon.draw();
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
