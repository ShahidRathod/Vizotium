#pragma once

#include "UIElements.h"
#include "parameters.h"
#include "Optimizer.h"


extern ColorSlider clr_select;

constexpr int nooption = no_optimizer_types() - 1;
constexpr float pnl_btn_height = 40.f;


std::array<Button, nooption> options;
std::array <std::string, nooption> options_txt;
std::array <OptimizerType, nooption> options_type;

TextInput option_select;



Ratio option_buttons_ratio(OptimizerType type) {
    
    
    std::vector<float> lens(nooption);

    float scale = font_height / pnl_btn_height;

    int k = 0;
    for (size_t i = 0; i < no_optimizer_types(); i++)
    {
        auto t = static_cast<OptimizerType>(i);

        if (t != type) {
            
            options_type[k] = t;
            options_txt[k] = give_optimizer_string(t);
            //dbg(options_txt[k]);
            lens[k] = scale * (float)render_length_x(options_txt[k]);
            k++;
        }
    }
   


    //std::swap(lens[0], lens[static_cast<int>(t)]);
    return Ratio{ std::move(lens) };


}




Layout options_layout(int i, glm::vec2 pos) {

    Ratio ratio = option_buttons_ratio(static_cast<OptimizerType>(i));
    return   Layout(
        ratio,
        Ratio{ 1 },
        UiQuadData{ pos,{ ratio.sum() / 1.5  ,pnl_btn_height },button_clr });

}


void setup_options() {

    Layout layout = options_layout(
        static_cast<int>(OptimizerType::Plain),
        { 0,0 });

    for (int i = 0;i < nooption;i++) {
        options[i] = Button(layout.iterate(), options_txt[i]);
    }

    set_active_all(options, false);

}



void update_option(OptimizerType t,glm::vec2 pos) {

    set_active_all(options, true);

    Layout layout = options_layout(static_cast<int>(t), pos);

    for (int i = 0;i < nooption;i++) {
        layout.interate_n_apply(options[i]);
        options[i].changeText(options_txt[i]);
    }
    

}



struct OptionSelector : Button {

    OptimizerType type;

    bool selecting = false;
    template<typename... Args>
    OptionSelector(Args... args) : Button(args...) {
        is_toggle = true;
    }

    void on_hover_enter() {
        selecting = true;
        //Button::on_hover_enter();
        glm::vec2 optn_pos = bottom_left();
        update_option(type, optn_pos);

    }
    
    bool contains_cursor() {
    
        return Button::contains_cursor() || (contains_cursor_all(options) && selecting);
    }

    void exit() {

        //Button::exit();
        set_active_all(options, false);
        selecting = false;
    }

    void on_click() {

        Button::on_click();
        dbg(is_toggle, button_toggle_on);

        glm::vec4& c = Color();

        if (button_toggle_on) Button::on_hover_enter();
        else Button::exit();

        dbg_iter(c, 4);

    }


    void update_interaction() {

        Button::update_interaction();

        int indx;
        if (is_active && 
            contains_cursor_all(options, indx) && 
            uistate.click) {

            changeText(options[indx].text32);
        }

    }
};

Button param_save_btn, param_reset_btn;
TextField param_status;

void setup_save_reset_btn() {
    UiQuadData d = {};

    param_save_btn = Button(d, "Save");
    param_reset_btn = Button(d, "Reset");
    param_status = TextField(d, "");

    set_active_all(false,
        param_reset_btn,
        param_save_btn,
        param_status);

}


struct OptimizerPanel : Interactable {

  
    static constexpr int nobuttons = 5;

    static constexpr int color_btn = 0;
    static constexpr int play = 1;
    static constexpr int pause = 2;
    static constexpr int reset = 3;
    static constexpr int exit_btn = 4;
    static constexpr float collaped_h = pnl_btn_height;
    static constexpr float width = (nobuttons - 1) * pnl_btn_height;
    static constexpr float formula_level_height = 35.f;
    static constexpr float line_text_border = 8.f;

    static constexpr glm::vec4 formula_text_clr = glm::vec4(0.95f, 0.97f, 1.f, 1.f);

    int btn_pressedno = 0;
    int btn_pressed = false;


    UiQuadData panel_span;
    UIFrame frame;
    OptionSelector name;
    std::vector<NumInputs> varibles;

    int epsilon_mantisa_indx = -1;
    int epsilon_exp_indx = -1;
    int eta_indx = -1;
    int beta_indx = -1;
    int beta1_indx = -1;
    int beta2_indx = -1;

    OptimizerParams params;
    std::vector<Optimizer> optimizers;
    std::vector <TextField> texts;
    MathSymbols math_symbols;
    std::array <ImgButton, nobuttons> buttons;

    UiQuadData save_btn_quad, reset_btn_quad;

    bool batched = false;
    bool expanded = false;
    bool slider_open = false;
    OptimizerType type;


    int optim_start, optim_end;

    glm::vec2 pos;


    void set_param(int indx, float val) {
        if (indx < 0 || indx >= varibles.size()) return;

        varibles[indx].change_value(val);

        if (indx == epsilon_mantisa_indx) params.epsilon_mantisa = val;
        else if (indx == epsilon_exp_indx) params.epsilon_exp = val;
        else if (indx == eta_indx) params.eta = val;
        else if (indx == beta_indx) params.beta = val;
        else if (indx == beta1_indx) params.beta1 = val;
        else if (indx == beta2_indx) params.beta2 = val;
    }

    void save_params() {

        OptimizerParams& next = params;

        next.epsilon_mantisa = get_variable_value(epsilon_mantisa_indx);
        next.epsilon_exp = get_variable_value(epsilon_exp_indx);
        next.eta = get_variable_value(eta_indx);
        next.beta = get_variable_value(beta_indx);
        next.beta1 = get_variable_value(beta1_indx);
        next.beta2 = get_variable_value(beta2_indx);

        commit_params();
    }

    void reset_params() {
        set_param(epsilon_mantisa_indx, default_epsilon_mantisa);
        set_param(epsilon_exp_indx, default_epsilon_exp);
        set_param(eta_indx, default_eta);
        set_param(beta_indx, default_beta);
        set_param(beta1_indx, default_beta1);
        set_param(beta2_indx, default_beta2);

        commit_params();
    }

    void commit_params() {
        for (Optimizer& o : optimizers) {
            o.params = params;
        }
    }

    void expand() {
        expanded = true;

        set_active_all(true, frame, name, math_symbols);
        set_active_all(varibles, true);
    }

    void collapse() {

        expanded = false;

        if (!name.button_toggle_on)  name.set_active(false);

        set_active_all(false, frame, math_symbols);
        slider_action(false);
        //buttons[color_btn].button_toggle_on = false;
        set_active_all(varibles, false);

    }

    OptimizerPanel() = default;

    OptimizerPanel(glm::vec2 pos, OptimizerType t);

    void on_hover_enter() {
        expand();
    }

    void exit() {
        collapse();
    }

    bool contains_cursor() {

        bool over_buttons = contains_cursor_all(buttons);
        bool over_options = contains_cursor_all(options);
        bool over_frame = frame.contains_cursor();
        bool over_name = name.contains_cursor();

        //dbg(over_buttons, over_options, over_frame, over_name, expanded);

        if (expanded) return
            over_buttons ||
            over_options ||
            frame.contains_cursor() ||
            name.contains_cursor() ||
            (slider_open && clr_select.frame.contains_cursor());

        return over_buttons || (name.button_toggle_on && name.contains_cursor());

    }

    void slider_action(bool on) {
        if (on == slider_open) return;
        slider_open = on;

        clr_select.set_active(on);

        float h = on ? -pnl_btn_height : pnl_btn_height;

        if (on) {
            clr_select.changePos(name.Pos());
        }

        translate_y(frame, h);
        translate_y(name, h);
        translate_texts({ 0.f, h });

        for (auto& v : varibles)
        {
            translate_y(v,h);
        }
    }

    void update_interaction() {
        

        name.update_interaction();
        update_interaction_all(varibles);
        Interactable::update_interaction();
        
        //say(mark);


        btn_pressed = false;
        if (uistate.click &&
            buttons[color_btn].is_toggle_on() &&
            !clr_select.contains_cursor()) {
            buttons[color_btn].button_toggle_on = false;
            slider_action(false);

        }

        for (int i = 0; i < nobuttons; i++) {
            buttons[i].update_interaction();

            if (clicked(buttons[i])) {
                btn_pressed = true;
                btn_pressedno = i;
            }

        }


        if (btn_pressed) {

            for (int i = 0;i < nobuttons;i++) {
                ImgButton& btn_i = buttons[i];

                glm::vec2 pos = btn_i.Pos();
                glm::vec2 edges = btn_i.Edges();

                //dbg_iter(pos, 2);
                //dbg_iter(edges, 2);
                dbg(btn_i.is_active);

            }

            switch (btn_pressedno)
            {

            case color_btn:
                slider_action(buttons[color_btn].is_toggle_on());
                break;

            case play:
            case pause:

                say(pressed);
                buttons[btn_pressedno].set_active(false);

                dbg(btn_pressedno, play, pause);
                
                buttons[btn_pressedno == pause ? play : pause]
                    .set_active(true);

                break;
            }

        }

        
        if (clr_select.sliding && buttons[color_btn].is_toggle_on()) {
            glm::vec3 clr = clr_select.pick_color();
            buttons[color_btn].img_color = glm::vec4(clr, 1);
            //dbg_iter(clr, 3);
        }


    }

    void translate_texts(glm::vec2 t) {
        for (auto& text : texts)
            text.changePos(text.field.pos + t);

        math_symbols.translate(t);
    }

    void translate_panel(glm::vec2 t) {
        
        translate(panel_span, t);
        translate(frame, t);
        translate(name, t);

        for (auto& v : varibles)
        {
            translate(v, t);
        }

        translate_texts(t);

        for (auto& b : buttons)
        {
            translate(b, t);
        }

        for (auto& v : varibles)
        {
            translate(v, t);
        }

    }
    

    void pnltranslate_y(float y) {
        translate_panel({ 0,y });

    }

    void Erase() {

        std::vector<int>& free_widgts = UiQuad::free_widgets;
        //dbg_iter_sz(free_widgts);
        //dbg_iter_sz(free_widgts);
        
        Erase_all(varibles);

        for (Optimizer& o : optimizers) o.delete_buffer();
        optimizers.clear();

        name.Erase();
        Erase_all(buttons);
        texts.clear();
        math_symbols.clear();
        frame.Erase();


    }
    
    constexpr float line_txt_scale() {
        return formula_level_height * 0.8f / font_height;
    }

    UiQuadData line_quad (glm::vec2 pos, const char32_t* str,int line_no) {

       

        float h = formula_level_height;
        float y = (1 + line_no) * h;

        pos += glm::vec2(line_text_border, -y);

        dbg_iter(pos, 2);

        float  w = render_length_x(str) * line_txt_scale();
        
        glm::vec2 edges = { w,formula_level_height };

        return UiQuadData{
            pos,
            edges,
            {}
        };


    }


    void line_quad_multi 
    (UiQuadData* res, glm::vec2 pos,const char32_t** str,float offset,int len,int line_no) {
        
        float pos_x = 0;
        for (int i = 0; i < len; i++)
        {
            res[i] = line_quad(pos, str[i], line_no);
            res[i].Pos().x+= pos_x;
            pos_x += res[i].Edges().x + offset;
            
        }
    }

    int add_formula_text(const char32_t* str) {



        texts.emplace_back(
            line_quad(name.Pos(), str, texts.size()),
            std::u32string(str),
            formula_text_clr);

        int ret_indx = texts.size() - 1;
        
        texts[ret_indx].set_scale(line_txt_scale());

        //add_test_frame(text_quad);

        return ret_indx;
    }


    int add_variable_hlpr(const char32_t* str, float val) {


        UiQuadData quads[2];

        const char32_t* str_lst[] = { str,U"    " };
        float offset = 5.f;

        line_quad_multi(quads, name.Pos(), str_lst, offset, 2, texts.size());


        texts.emplace_back(
            quads[0],
            std::u32string(str),
            formula_text_clr);


        varibles.emplace_back(quads[1], "");
        NumInputs& var = varibles.back();
        var.iter.is_resizable = true;
        var.re_scale_quad({ 1,0.75 });
        var.change_value(val);

        return static_cast<int>(varibles.size()) - 1;
    }


    int add_variable(const char32_t* chr, float val) {
        std::u32string str = chr;
        str += U" = ";
        return add_variable_hlpr(str.c_str(), val);
    }


    void make_epsilon(float mantissa = default_epsilon_mantisa, float exponent = default_epsilon_exp) {

        std::u32string first_half = UNI_EPSILON U" = ";

        epsilon_mantisa_indx = add_variable_hlpr(first_half.c_str(), mantissa);
        texts.pop_back();

        std::u32string full = first_half;
        full += U"      * 10^";

        epsilon_exp_indx = add_variable_hlpr(full.c_str(), exponent);

    }


    void build_formulas() {
        switch (type) {
        case OptimizerType::Plain:
            build_plain_formula();
            break;
        case OptimizerType::Adam:
            build_adam_formula();
            break;
        case OptimizerType::Rms:
            build_rms_formula();
            break;
        case OptimizerType::AdaGrad:
            build_adagrad_formula();
            break;
        case OptimizerType::Momentum:
            build_momentum_formula();
            break;
        default:
            break;
        }
    }


    float get_variable_value(int indx) const {
        if (indx < 0 || indx >= static_cast<int>(varibles.size()))
            return 0.f;
        return varibles[indx].value;
    }

 

    float& epsilon_mantisa() { return varibles[epsilon_mantisa_indx].value; }
    float& epsilon_exp() { return varibles[epsilon_exp_indx].value; }
    float epsilon() const {
        return varibles[epsilon_mantisa_indx].value *
            std::pow(10.f, varibles[epsilon_exp_indx].value);
    }

    float& eta() { return varibles[eta_indx].value; }
    float& beta() { return varibles[beta_indx].value; }
    float& beta1() { return varibles[beta1_indx].value; }
    float& beta2() { return varibles[beta2_indx].value; }

    void pop_save_reset_btns() {

    }

    void build_plain_formula() {

        eta_indx = add_variable(UNI_ETA, default_eta);

        int text_indx = add_formula_text(
            UNI_THETA UNI_SUB_T UNI_SUB_PLUS UNI_SUB_1
            U" = " UNI_THETA UNI_SUB_T
            U" - " UNI_ETA UNI_NABLA U"L(" UNI_THETA UNI_SUB_T U")");
       

        
    }

    void build_adam_formula() {

        beta1_indx = add_variable(UNI_BETA UNI_SUB_1, default_beta1);
        beta2_indx = add_variable(UNI_BETA UNI_SUB_2, default_beta2);
        make_epsilon();
        eta_indx = add_variable(UNI_ETA, default_eta);

        add_formula_text(
            U"g" UNI_SUB_T U" = " UNI_NABLA U"L(" UNI_THETA UNI_SUB_T U")");

        add_formula_text(
            U"m" UNI_SUB_T U" = " UNI_BETA UNI_SUB_1 U" m" UNI_SUB_T UNI_SUB_MINUS UNI_SUB_1
            U" + (1 - " UNI_BETA UNI_SUB_1 U") g" UNI_SUB_T);

        add_formula_text(
            U"v" UNI_SUB_T U" = " UNI_BETA UNI_SUB_2 U" v" UNI_SUB_T UNI_SUB_MINUS UNI_SUB_1
            U" + (1 - " UNI_BETA UNI_SUB_2 U") g" UNI_SUB_T UNI_SUPER_2);

        // m_hat_t = m_t / (1 - beta_1^t)

        int numr = add_formula_text(U"m = m");

        math_symbols.subscript(texts[numr], 0, U't');
        math_symbols.hat(texts[numr], 0);
        math_symbols.subscript(texts[numr], 4, U't');
        math_symbols.hat(texts[numr], 4);

        int denom = add_formula_text(U"1-" UNI_BETA);

        math_symbols.divide(texts[numr], texts[denom], 4, 5);

      
        math_symbols.subscript(texts[denom], 2, U'1');
        math_symbols.superscript(texts[denom], 2, U't');


        // v_hat_t = v_t / (1 - beta_2^t)

        int numr2 = add_formula_text(U"v = v");

        math_symbols.subscript(texts[numr2], 0, U't');
        math_symbols.hat(texts[numr2], 0);
        math_symbols.subscript(texts[numr2], 4, U't');
        math_symbols.hat(texts[numr2], 4);

        int denom2 = add_formula_text(U"1-" UNI_BETA);

        math_symbols.divide(texts[numr2], texts[denom2], 4, 5);

        math_symbols.subscript(texts[denom2], 2, U'2');
        math_symbols.superscript(texts[denom2], 2, U't');


        // theta_{t+1} = theta_t - eta * m_hat_t / (sqrt(v_hat_t) + epsilon)

        int numr3 = add_formula_text(
            UNI_THETA UNI_SUB_T UNI_SUB_PLUS UNI_SUB_1
            U" = " UNI_THETA UNI_SUB_T U" - " UNI_ETA U" m");

        math_symbols.subscript(texts[numr3], 14, U't');
        math_symbols.hat(texts[numr3], 14);

        int denom3 = add_formula_text(U" v+" UNI_EPSILON);

        math_symbols.divide(texts[numr3], texts[denom3], 14, 15);

       
        math_symbols.subscript(texts[denom3], 1, U't');
        math_symbols.hat(texts[denom3], 1);
        math_symbols.sqrt(texts[denom3], 1, 2);

        //add_formula_text(U"1-" UNI_BETA);
    }

    void build_rms_formula() {
        beta_indx = add_variable(UNI_BETA, default_beta);
        make_epsilon();
        eta_indx = add_variable(UNI_ETA, default_eta);

        // g_t = nabla L(theta_t)
        add_formula_text(
            U"g" UNI_SUB_T U" = " UNI_NABLA U"L(" UNI_THETA UNI_SUB_T U")");

        // v_t = beta v_{t-1} + (1 - beta) g_t^2
        add_formula_text(
            U"v" UNI_SUB_T U" = " UNI_BETA U" v" UNI_SUB_T UNI_SUB_MINUS UNI_SUB_1
            U" + (1 - " UNI_BETA U") g" UNI_SUB_T UNI_SUPER_2);

        // theta_{t+1} = theta_t - eta g_t / (sqrt(v_t) + epsilon)
        {
            int numr = add_formula_text(
                UNI_THETA UNI_SUB_T UNI_SUB_PLUS UNI_SUB_1
                U" = " UNI_THETA UNI_SUB_T U" - " UNI_ETA U" g" UNI_SUB_T);

            int denom = add_formula_text(U" v+" UNI_EPSILON);
            math_symbols.divide(texts[numr], texts[denom], 12, 16);

            math_symbols.subscript(texts[denom], 1, U't');
            math_symbols.sqrt(texts[denom], 1, 2);
        }

    }

    void build_adagrad_formula() {
        make_epsilon();
        eta_indx = add_variable(UNI_ETA, default_eta);

        // g_t = nabla L(theta_t)
        add_formula_text(
            U"g" UNI_SUB_T U" = " UNI_NABLA U"L(" UNI_THETA UNI_SUB_T U")");

        // G_t = G_{t-1} + g_t^2
        add_formula_text(
            U"G" UNI_SUB_T U" = G" UNI_SUB_T UNI_SUB_MINUS UNI_SUB_1
            U" + g" UNI_SUB_T UNI_SUPER_2);

        // theta_{t+1} = theta_t - eta g_t / (sqrt(G_t) + epsilon)
        {
            int numr = add_formula_text(
                UNI_THETA UNI_SUB_T UNI_SUB_PLUS UNI_SUB_1
                U" = " UNI_THETA UNI_SUB_T U" - " UNI_ETA U" g" UNI_SUB_T);

            int denom = add_formula_text(U" G+" UNI_EPSILON);
            math_symbols.divide(texts[numr], texts[denom], 12, 16);

            math_symbols.subscript(texts[denom], 1, U't');
            math_symbols.sqrt(texts[denom], 1, 2);
        }
    }

    void build_momentum_formula() {
        beta_indx = add_variable(UNI_BETA, default_beta);
        eta_indx = add_variable(UNI_ETA, default_eta);

        // g_t = nabla L(theta_t)
        add_formula_text(
            U"g" UNI_SUB_T U" = " UNI_NABLA U"L(" UNI_THETA UNI_SUB_T U")");

        // v_t = beta v_{t-1} + g_t
        add_formula_text(
            U"v" UNI_SUB_T U" = " UNI_BETA U" v" UNI_SUB_T UNI_SUB_MINUS UNI_SUB_1
            U" + g" UNI_SUB_T);

        // theta_{t+1} = theta_t - eta v_t
        add_formula_text(
            UNI_THETA UNI_SUB_T UNI_SUB_PLUS UNI_SUB_1
            U" = " UNI_THETA UNI_SUB_T U" - " UNI_ETA U" v" UNI_SUB_T);
    } 

    void draw() {
        name.draw();
        if (frame.is_active)
            for (auto& t : texts) t.draw();

        math_symbols.draw();
        draw_all(buttons);
        draw_all(varibles);


    }
};

inline OptimizerPanel::OptimizerPanel(glm::vec2 pos, OptimizerType t) {
    this->pos = pos;
    type = t;

    UiQuadData button_row{ pos,{ width,pnl_btn_height },button_clr };


    Layout base_layout2{
        Ratio{ 1 } * 2,
        Ratio{ 1 } * 2,
        { pos,{ 2 * width,2 * pnl_btn_height },button_clr }
    };

    Layout panel_layout{
        Ratio{ 1 } * (nobuttons - 1) ,
        Ratio{ 1 },
        base_layout2.iterate()
    };


    auto make_button = [&](std::string name, bool iter = true) {
        UiQuadData btn_rec = iter ? panel_layout.iterate() : panel_layout.currnt_quad;
        return ImgButton{ btn_rec,
            R"(button textures\)" + name + ".png" };

        };

    buttons[color_btn] = make_button("color icon");
    buttons[play] = make_button("play");
    buttons[play].set_active(false);
    buttons[pause] = make_button("pause", false);
    //buttons[pause].set_active(false);
    buttons[reset] = make_button("reset");
    buttons[exit_btn] = make_button("exit");
    buttons[color_btn].is_toggle = true;


    name = OptionSelector(
        base_layout2.iterate(),
        give_optimizer_string(type));


    frame = UIFrame{ {} };

    build_formulas();

    float content_width = 0.f;
    float st = name.Pos().x;

    for (auto& text : texts) {
        UiQuadData span = text.iter.text_span();
        content_width = std::max(content_width, st + span.edges.x);
        //add_test_frame(span);
    }

    for (auto& v: varibles) {
        UiQuadData span = v.iter.text_span();
        content_width = std::max(content_width, span.pos.x + span.edges.x);
        dbg(content_width, st + span.edges.x);
        //add_test_frame(span);
    }

    content_width -= st;

    int levels = std::max<int>(1, texts.size());
    float frame_h = levels * formula_level_height;
    float frame_w = content_width;

    
    auto frame_edges = glm::vec2(frame_w + 2 * line_text_border, frame_h);
    
    panel_span = base_layout2.iterate_n(2);
    panel_span.edges = frame_edges;
    translate_y(panel_span, -(pnl_btn_height + frame_h));
    frame.Data() = panel_span;

    //add_test_frame(frame.Data());

    //translate_y(frame, -pnl_btn_height);

    name.type = t;
    collapse();
    //expand();
}



struct DropDown : Interactable {

    std::vector <OptimizerPanel> panels;
    Button add_btn;
    glm::vec2 pos;

    DropDown(glm::vec2 pos) {
        this->pos = pos;

        glm::vec2 edges = { (OptimizerPanel::nobuttons - 1) * pnl_btn_height, OptimizerPanel::collaped_h };
        add_btn = Button{ UiQuadData{ pos, edges, button_clr }, "+" };
    }


    void shift_panel(int i, float dis) {
        panels[i].pnltranslate_y(dis);
    }

    void shift_panels(int st, int end, float dis) {
        for (int i = st;i < end;i++) shift_panel(i, dis);
    }


    void remove_panel(int pno) {

        float dis = 3 * add_btn.Edges().y / 2;
        OptimizerPanel& p = panels[pno];
        int p_sz = panels.size();

        p.collapse();
        p.Erase();
        say(exit pressed);

        dis = 3 * add_btn.Edges().y / 2;
        translate_y(add_btn, dis);

        if (pno < p_sz - 1) shift_panels(pno + 1, p_sz, dis);

        for (int i = pno + 1;i < p_sz;i++) {

            panels[i - 1] = std::move(panels[i]);
        }

        panels.resize(p_sz - 1);
    }


    void update_interaction() {
        add_btn.update_interaction();
        update_interaction_all(panels);

        if (clicked_final(add_btn)) {
            float offset = add_btn.Edges().y;
            float gap = offset / 2;

            int sz = static_cast<int>(OptimizerType::COUNT);
            auto type = static_cast<OptimizerType> (panels.size() % sz);
            panels.emplace_back(add_btn.Pos(), type);
            translate_y(add_btn, -(offset + gap));

        }

        for (int i = 0; i < panels.size(); i++) {
            auto& p = panels[i];
            float dis = 0;
            if (p.btn_pressed) {
                switch (p.btn_pressedno) {

                case OptimizerPanel::exit_btn:
                    remove_panel(i);
                    break;

                default:
                    break;
                }
            }
        }

        int selected;
        int active_panel;
        bool on_panels = contains_cursor_all(panels, active_panel);
        OptimizerPanel* active_pnl = nullptr;

        if (on_panels)   active_pnl = &panels[active_panel];;

        if (contains_cursor_all(options, selected) && uistate.click) {

            glm::vec2 pos = active_pnl->pos;
            active_pnl->Erase();

            *active_pnl = OptimizerPanel{ pos,options_type[selected] };
            active_pnl->expand();
            active_pnl->name.selecting = true;
            //dbg_iter(active_pnl.frame.Color(), 4);
        }


        for (int i = 0; i < panels.size(); i++) {
            Button& nme = panels[i].name;
            bool set_active_f = true;
            if (on_panels) {

                float active_pnl_st = active_pnl->name.top_left().y;
                float active_pnl_end = active_pnl->frame.Pos().y;
                float y = nme.top_left().y;
                bool is_inside = open_bound_UI(active_pnl_end, y, active_pnl_st);


                //dbg(active_pnl_st, y, active_pnl_end);

                if (i > active_panel && is_inside) 
                    nme.set_active(false);

            }
            else {
                nme.set_active(nme.button_toggle_on);
            }
        }

    }

        

    
};
