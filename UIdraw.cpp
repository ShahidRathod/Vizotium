#include "pch.h"

#include "UIElements.h"
#include "OptimizerPanel.h"

std::vector<Button> buttons;
std::vector<Slider> sliders;
std::vector<OptimizerPanel> optimizer_panels;

std::unique_ptr<DropDown> dropdown;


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

    /*for (int i = 0; i < 2;i++) {
        float x = quad.pos[i] - quad.edges[i];
        if (x < 0) {
            quad.pos[i] = quad.edges[i];
            quad.edges[i] -= x;
        }
    }*/

    //UiQuadData test_quad = test.field;
    //quad.color = button_clr;
    quad.color = {};
    test_frame = UIFrame{ quad };

}

extern void setup_save_reset_btn();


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
    

    //sliders[0].ChangePos({ 0,0 });
   /* optimizer_panels.emplace_back(
        glm::vec2{ 200, 100 },
        OptimizerType::Plain
    );
*/
    dropdown = std::make_unique<DropDown>(glm::vec2{ 20.f, winheight - 60.f });

  
      /*UiBorder({10.f, 600.f},
          { 50.f, 50.f },
          1);*/

    UiQuadData d = UiQuadData{ { 200, 200 },{ 200, 100 },{ 1, 0, 0, 1 } };

    // UiQuad q{ d }; red patch made for border testing

    constexpr int h = 4;
    constexpr int v = 2;

    Ratio r = Ratio{ 2, 1 } * 2;

    //dbg_iter(r.values, r.values.size());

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

    clr_select = ColorSlider{UiQuadData{{400,400},{250,30},glm::vec4(0)}};
    clr_select.changePos({ 0,0 });
    /*input = TextInput(UiQuadData{{0, 0},{300, 50}, button_clr}, "text");*/

    input.changeText(UNI_SQRT "g" UNI_HAT UNI_HLINE UNI_HLINE UNI_SUB_T UNI_SUM);
    input.draw();


    setup_options();
    setup_save_reset_btn();
    
}



void render_ui() {
   

    clr_select.draw();


    draw_widgets();

    for (auto& t : logo_texts)
        t.draw();

    for (auto& b : buttons) {
        b.draw();
    }

    for (auto& s : sliders) {
        s.draw();
    }

  /*  for (auto& p : optimizer_panels) {
        p.draw();
    }*/

    if (dropdown) {
        dropdown->add_btn.draw();
        for (auto& p : dropdown->panels) {
            p.draw();

            //dbg_iter(p.frame.Color(), 4);
        }
    }
    

    draw_all(options);
    //input.draw();

}

void update_ui() {

    /*dbg_iter_multi((float*)&d, 4, 2);
    auto button_data = buttons[0].Data();
    dbg_iter_multi((float*)&button_data, 4, 2);
    */

    //set_active_all(options, true);
    for (auto& b : buttons) {
        b.update_interaction();
    }

    for (auto& s : sliders) {

        //dbg_iter(s.back.Color(), 4);
        s.update_interaction();
    }

    /*for (auto& p : optimizer_panels) {

        p.update_interaction();

        for (int i = 0; i < 4; i++) {
           /* dbg(i);
            say(\n);
            dbg_iter(p.buttons[i].on_color, 4);
            dbg_iter(p.buttons[i].off_color, 4);
            dbg_iter(p.buttons[i].border_off_clr, 4);
            dbg_iter(p.buttons[i].border_on_clr, 4);
            */
            /*UiQuadData data = p.buttons[i].Data();

            //dbg_iter(data.color, 4);
            for (int k = 0; k < 4; k++)
            {
                UiQuadData side_data = p.buttons[i].sides[k].Data();

                //dbg_iter(side_data.color, 4);
            }

        }
        */
        //say(\n\n);

    

    input.update_interaction();
    clr_select.update_interaction();

    if (dropdown) {
        dropdown->update_interaction();
    }

    update_interaction_all(options);

}
