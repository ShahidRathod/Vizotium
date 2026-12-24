#pragma once

#include <charconv>

#include "UIrender.h"
#include "Layout.h"
#include "textrender.h"
#include "pch.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "TextField.h"
#include "special_chars.h"


struct UIFrame : UiQuad, UiBorder {

    UIFrame() {}

    UIFrame(UiQuadData recb, float border = 1) :
        UiBorder(recb.pos, recb.edges, border),
        UiQuad(recb) {
    }

    void changePos(glm::vec2 pos) {
        UiQuad::changePos(pos);
        UiBorder::changePos(pos);
    }

    void changeEdges(glm::vec2 edges) {
        UiQuad::changeEdges(edges);
        UiBorder::changeEdges(edges);
    }

    void set_active(bool v) {
        UiQuad::set_active(v);
        UiBorder::set_active(v);
    }

    void Erase() {
        UiQuad::Erase();
        UiBorder::Erase();
    }
};


struct Label : UIFrame, TextField {

    Label() {}

    Label(
        UiQuadData recb,
        std::string str,
        glm::vec4 t_clr = glm::vec4(1)
    ) :
        UIFrame(recb),
        TextField(recb, str, t_clr) {

        //dbg(font_height);
    }

    void draw() {
        if (is_active) TextField::draw();
    }

    void changePos(glm::vec2 pos) {

        UIFrame::changePos(pos);

        TextField::changePos(pos);
    }

    void changeEdges(glm::vec2 edge) {
        UIFrame::changeEdges(edge);
        TextField::changeEdges(edge);
    }

    void Erase() {
        UIFrame::Erase();
    }

};


struct Interactable {

    bool was_cursr_in = false;
    bool is_cursr_in = false;
   

    virtual void on_interaction() {}
    virtual void on_click() {}
    virtual void on_release() {}
    virtual bool contains_cursor() { return 0; }
    virtual void on_hover_enter() {}
    virtual void exit() {}
    virtual void out_click() {}

    void update_interaction() {

        is_cursr_in = contains_cursor();

        //dbg(is_cursr_in);

        if (is_cursr_in || was_cursr_in) {

            on_interaction();

            if (!was_cursr_in && is_cursr_in) {
                on_hover_enter();
            }

            else if (was_cursr_in && !is_cursr_in) {
                exit();
            }

            if (uistate.click) on_click();

        }

        if (!is_cursr_in && uistate.click)
            out_click();

        was_cursr_in = is_cursr_in;

    }

};


constexpr glm::vec4 button_clr =
glm::vec4(0.2f, 0.6f, 1.f, 0.8f);

constexpr glm::vec4 button_clr_on =
glm::vec4(0.6f, 0.6f, 1.f, 0.8f);


struct Button : Interactable, Label {

    glm::vec4 on_color = button_clr_on;
    glm::vec4 off_color = button_clr;
    glm::vec4 border_on_clr = glm::vec4(1);
    glm::vec4 border_off_clr = glm::vec4(0.7, 0.7, 0.7, 1);

    bool is_toggle = false;
    bool button_toggle_on = false;


    Button() {}

    bool contains_cursor() {
        return Label::contains_cursor() || button_toggle_on;
    }

    template<typename... Args>
    Button(Args... args) : Label(args...) {

    }


    void on_hover_enter() {

        Color() = on_color;
        changeBorderColor(border_on_clr);
    }

    void exit() {
        Color() = off_color;
        changeBorderColor(border_off_clr);

    }

    void on_click() {
        if (is_toggle) button_toggle_on ^= 1;
    }
    
    void out_click() {
        button_toggle_on = 0;
    }

    bool is_toggle_on() {
        return is_toggle && button_toggle_on;
    }

};


struct ImgButton : Button {

    GLuint tex;
    int width, height, channels;

    ImgButton() {}

    void load_texture(std::string path) {

        unsigned char* a_data = stbi_load(
            path.c_str(),
            &width,
            &height,
            &channels,
            0);

        //dbg(channels);

        if (!a_data)
            std::cout << RED << "Failed to load image\n" << RESET;

        generate_texture(tex, a_data, width, height, GL_RED, GL_RGB);

    }

    template <typename... Args>
    ImgButton(Args... args): Button(args...) {

        std::string path = TextField::to8(text32);
        load_texture(path);

    }

    void draw() {
        if (is_active) {    
            initiate_texture_program( 0);
            uplaod_text_color(glm::vec4{ 1 }); 
            // color of button texture is full white 
            draw_texture(Pos(), Edges(), tex);
        }
    }


};


using rgb8 = glm::vec<3, uint8_t>;


struct TextInput : Button {

    glm::vec4 clr_temp;
    bool taking_input = false;
    std::u32string prev_text;
    inline static int backspace_delay = 50;
   
    bool has_changed = false;

    TextInput() {}

    void revert() {
        changeText(prev_text);
        has_changed = false;
    }

    TextInput(std::string text) {
        changeText(text);
        prev_text = text32;
    }

    template<typename... Args>
    TextInput(Args... args) : Button(args...) {
        prev_text = text32;
    }


    void enter_input() {
        taking_input = true;
        invert_color(text_clr);
        Color() = glm::vec4(1);
    }

    void exit_input() {
        taking_input = false;
        has_changed = true;
        if (is_cursr_in)
            on_hover_enter();
        else
            exit();
        invert_color(text_clr);
       
    }
    
    void exit() {
        if (taking_input) return;
        Button::exit();
    }

    void on_click() {
        if (taking_input) return;
        Button::on_hover_enter();
        enter_input();
        //dbg(taking_input);
    }

    void out_click() {        
        if (!taking_input) return;
        Button::exit();
        exit_input();
    }



    void update_interaction() {
        has_changed = false;

        Button::update_interaction();

        if (taking_input) {

            std::u32string new_text = text32;
            auto delay = [&]() {
                backspace_delay--;
                if (backspace_delay <= 0) {
                    new_text.pop_back();
                    backspace_delay = 5;
                }
                };

            if (chars_pressed.size() != 0) {
            
                dbg(chars_pressed);
            }

            if (text32.size() != 0) {

                dbg(backspace_delay);
                PROCESS(KEY_BACKSPACE,

                    new_text.pop_back(); backspace_delay = 50,
                    delay(),
                    backspace_delay = 50);
            }

            utf8::utf8to32(
                chars_pressed.begin(), chars_pressed.end(),
                std::back_inserter(new_text));
            if (new_text != text32) changeText(new_text);
            dbg(taking_input, TextField::to8(text32), TextField::to8(new_text),
                chars_pressed);

            PROCESS(KEY_ESCAPE,
                out_click(); revert(),
                nofn(),
                nofn());;

            PROCESS(KEY_ENTER,
                exit_input();,
                nofn(),
                nofn());
        }

    }
};


inline bool parse_float_full(const std::string& str, float& out) {
    if (str.empty()) return false;

    const char* begin = str.data();
    const char* end = begin + str.size();

    float value = 0.f;
    auto [ptr, ec] = std::from_chars(begin, end, value);

    if (ec != std::errc{} || ptr != end) return false;

    out = value;
    return true;
}


struct NumInputs : TextInput {

    float value = 0.f;
    float prev_val = 0.f;

    NumInputs() {}

    template<typename... Args>
    NumInputs(Args... args) : TextInput(args...) {
        value = std::stof(TextField::to8(text32));
    }

    void revert() {
        TextInput::revert();
        parse_float_full(TextField::to8(text32), value);
    }

    void on_click() {
        if (taking_input) return;
        prev_text = text32;
        TextInput::on_click();
    }


    void change_value(float v) {
        
        changeText( std::format("{:.4f}", v));
        value = v;
    }

    void change_value(std::string val) {

        changeText(val);
        float parsed = 0.f;
        if (parse_float_full(TextField::to8(text32), parsed))
            value = parsed;
        else
            changeText(prev_text);


    }
    
    void update_interaction() {
        TextInput::update_interaction();
        if (has_changed) change_value(TextField::to8(text32));
    }


    void out_click() {
        if (!taking_input) return;
        change_value(TextField::to8(text32));
        TextInput::out_click();
    }

};


float inverse_lerp(float val, float min_bound, float max_bound) {
    return (val - min_bound) / (max_bound - min_bound);
}

float remap(float start, float end, float min_bound, float max_bound, float val){
    return start + (end - start) * inverse_lerp(val, min_bound, max_bound);
}

struct Track : Interactable {

    UiQuadData track;
    Button thumb;
    bool sliding = false;

    Track() {}

    float x_min() { return track.pos.x; }
    float x_max() { return x_min() + track.edges.x - thumb.Edges().x; }

    Track(UiQuadData track_quad) {

        track = track_quad;
        UiQuadData button_frame = track;
        button_frame.edges.x = button_frame.edges.y;
        thumb = Button{ button_frame, "" };

    }

    void on_hover_enter() {
        thumb.on_hover_enter();
    }

    void exit() {
        thumb.exit();
    }

    bool contains_cursor() {

        bool in_thumb = thumb.contains_cursor();
        bool in_track = track.contains_cursor();

        //dbg(in_thumb, in_track);

        sliding = (in_thumb || in_track) ||
            (was_cursr_in && uistate.mouse_on);

        return sliding;
    }

    void on_interaction() {

        if (sliding && uistate.mouse_on) {

            float thumb_x = thumb.Edges().x;

            glm::vec2 new_pos = thumb.Pos();
            new_pos.x = glm::clamp(uistate.mouse_pos.x - thumb_x / 2, x_min(), x_max());
            thumb.changePos(new_pos);
        }
    }

    // 0..1 position of the thumb along the track
    float fraction() {
        return inverse_lerp(thumb.Pos().x, x_min(), x_max());
    }

    void set_fraction(float f) {
        glm::vec2 new_pos = thumb.Pos();
        new_pos.x = remap(x_min(), x_max(), 0.f, 1.f, f);
        thumb.changePos(new_pos);
    }

    void Erase() {
        thumb.Erase();
    }

    void set_active(bool v) {
        thumb.set_active(v);
    }

    void changePos(glm::vec2 pos) {
        glm::vec2 trnslate = pos - track.pos;
        track.changePos(pos);
        translate(thumb, trnslate);
    }
};

struct Slider : Interactable {

    UIFrame back;
    Track bar;

    NumInputs min_l, val_l, max_l;
    TextField min_sep, max_sep;

    std::string var_name;
    float val = 0;

    static constexpr float track_thickness = 5;
    static constexpr float slider_thikness = 10 * track_thickness;

    Layout base_layout, labels_layout;

    void ChangePos(glm::vec2 pos) {

        back.changePos(pos);
        base_layout.reset_pos(pos);

        base_layout.iterate_apply_pos(bar);

        labels_layout.reset_pos(base_layout.iterate().pos);
        labels_layout.iterate_apply_pos(min_l, min_sep, val_l, max_sep, max_l);
        dbg_iter(min_l.field.pos, 2);
    }


    Slider(std::string name, glm::vec2 pos_, float len) {

        var_name = name + " : ";
        back = UIFrame(UiQuadData{
            pos_,
            { len, slider_thikness },
            button_clr }
            );

        base_layout = Layout(
            Ratio{ 1 },
            Ratio{ 1,1.5 },
            back.Data()
        );

        bar = Track(base_layout.iterate());

        labels_layout = Layout (
            Ratio{ 3, 1,3,1,3 },
            Ratio{ 1 },
            base_layout.iterate());



        auto input_color= [&](NumInputs& inp) {
            inp.off_color = inp.border_off_clr = glm::vec4(0);
            inp.changeBorderColor(glm::vec4(0));
            inp.changeColor(glm::vec4(0));
            };

        

        min_l = NumInputs(labels_layout.iterate(), "0");
        min_sep = TextField(labels_layout.iterate(), "<");
        val_l = NumInputs(labels_layout.iterate(), "0");
        max_sep = TextField(labels_layout.iterate(), "<");
        max_l = NumInputs(labels_layout.iterate(), "1");

       
        input_color(min_l);
        input_color(max_l);
        input_color(val_l);
    }

    void update_thumb_pos() {

        bar.set_fraction(inverse_lerp(val_l.value, min_l.value, max_l.value));

    }

    void update_interaction() {

        auto bound_check = [&](
            NumInputs& small,
            NumInputs& large, bool condi = true) {

                if ((small.has_changed || large.has_changed)
                    && small.value >= large.value && condi) {

                    (small.has_changed ? small : large).revert();
                }
            };


        min_l.update_interaction();
        max_l.update_interaction();
        val_l.update_interaction();
        
        bound_check(min_l, max_l);

        bound_check(val_l, max_l, val_l.value != max_l.value);
        bound_check(min_l, val_l, val_l.value != min_l.value);


        if (min_l.has_changed ||
            max_l.has_changed ||
            val_l.has_changed) {
            
            //dbg(min_l.has_changed,
                //max_l.has_changed,
                //val_l.has_changed);

            update_thumb_pos();
        }

        bar.update_interaction();

        if (bar.sliding) {

            val = remap(min_l.value, max_l.value,
                bar.x_min(), bar.x_max(), bar.thumb.Pos().x);
            val_l.change_value(val);

            //dbg(val);
        }
    }

    void draw() {

        min_sep.draw();
        val_l.draw();
        max_sep.draw();
        min_l.draw();
        max_l.draw();

        //glm::vec4 clr = min_l.Color();
        //dbg_iter(clr, 4);

    }

    void Erase() {
        back.Erase();
        bar.Erase();
        min_l.Erase();
        val_l.Erase();
        max_l.Erase();
    }

    void set_active(bool v) {
        back.set_active(v);
        bar.set_active(v);
        min_l.set_active(v);
        val_l.set_active(v);
        max_l.set_active(v);
    }
};


float to_hue(float x, float norm) {
    return  360 * ((float)x / norm);
}


struct ColorSlider : Track {

    UIFrame frame;
    ColorSlider() {}
    unsigned char* data;

    bool panel_on = false;

    inline static constexpr int px_size = 256;
    GLuint tex;
    rgb8 clr_data[3 * px_size];


    glm::vec3 pick_color() {
        float hue = to_hue(1 - fraction(), 1);
        return glm::rgbColor(glm::vec3{ hue,1,1 });

    }

    void update_thumb_clr() {
        glm::vec4 thumb_new_clr = glm::vec4(pick_color(), 1);
        thumb.changeColor(thumb_new_clr);
        thumb.changeBorderColor(thumb_new_clr);
        thumb.border_off_clr =
            thumb.on_color =
            thumb.off_color = thumb_new_clr;
    }


    ColorSlider(UiQuadData quad) : Track(quad) {
        frame = UIFrame{ quad };

        thumb.changeEdges(glm::vec2(thumb.Edges().x / 4, thumb.Edges().y));

        for (int i = 0; i < px_size; i++)
        {
            float hue = to_hue(i, px_size);
            glm::vec3 clr = glm::rgbColor(glm::vec3{ hue,1,0.5 });

            for (int k = 0; k < 3; k++)
            {
                clr_data[i][k] = (uint8_t)(255 * clr[k]);
            }

        }

        int width = px_size, height = 1, channels;
        generate_texture(
            tex,
            (uint8_t*)(clr_data),
            width,
            height,
            GL_RGB,
            GL_RGB);

        update_thumb_clr();
    }

    void on_interaction() {
        Track::on_interaction();

        if (sliding) {
            update_thumb_clr();
        }
    }

    void draw() {
        if (!frame.is_active) return;
        initiate_texture_program(1);
        uplaod_text_color(glm::vec4(0));
        // color is irreleveant here
        draw_texture(frame.Pos(), frame.Edges(), tex);
    }

    void Erase() {
        Track::Erase();
        frame.Erase();
    }
    
    void changePos(glm::vec2 pos) {
        frame.changePos(pos);
        Track::changePos(pos);
    }

    void set_active(bool v) {
        Track::set_active(v);
        frame.set_active(v);
    }
};

extern ColorSlider clr_select;

struct OptimizerPanel : Interactable {
    UiQuadData panel_span;
    UIFrame frame;
    TextInput name;
    std::vector<Button> varibles;
    std::vector <TextField> texts;

    static constexpr int nobuttons = 5;

    static constexpr int color_btn = 0;
    static constexpr int play = 1;
    static constexpr int pause = 2;
    static constexpr int reset = 3;
    static constexpr int exit_btn = 4;
    static constexpr float height = 40.f;
    static constexpr float collaped_h = height;
    static constexpr float width = nobuttons * height;

    int btn_pressedno = 0;
    int btn_pressed = false;


    std::array <ImgButton, nobuttons> buttons;
    bool expanded = false;
    OptimizerType type;
    

    void expand() {
        expanded = true;
        frame.set_active(true);
        name.set_active(true);
    }

    void collapse() {
        expanded = false;
        frame.set_active(false);
        name.set_active(false);
        buttons[color_btn].button_toggle_on = false;
    }

    OptimizerPanel() = default;

    OptimizerPanel(glm::vec2 pos, OptimizerType t) {

        pos.y -= height * 3;
        type = t;

        glm::vec2 span_edge(nobuttons  * height, 4 * height);

        panel_span = { pos,span_edge,button_clr };

        Layout base_layout {
            Ratio{ 1 },
            Ratio{ 2 ,1,1 },
            panel_span
        };

        frame = UIFrame{ base_layout.iterate()};

        name = TextInput(
            base_layout.iterate(),
            give_optimizer_string(type));

        glm::vec2 name_frame_shift = glm::vec2(nobuttons * height, height);
        
        translate(name, name_frame_shift);
        translate(frame, name_frame_shift);

        Layout panel_layout{
           Ratio{ 1 } * nobuttons,
           Ratio{ 1 },
           base_layout.iterate()
        };

        auto make_button = [&](std::string name) {
            return  ImgButton{ panel_layout.iterate(),
                R"(button textures\)" + name + ".png" };

            };

        buttons[color_btn] = make_button("color icon");
        buttons[play] = make_button("play");
        buttons[pause] = make_button("pause");
        buttons[reset] = make_button("reset");
        buttons[exit_btn] = make_button("exit");
        buttons[color_btn].is_toggle = true;

        collapse();

    }

    void on_hover_enter() {
        expand();
    }

    void exit() {

        slider_action(false);
        collapse();
    }

    bool contains_cursor() {
        bool over_buttons = false;

        for (auto& b : buttons) {
            if (b.contains_cursor()) {
                over_buttons = true;
                break;
            }
        }

        if (expanded) return
            over_buttons ||
            frame.contains_cursor() ||
            name.contains_cursor() ||
            (buttons[color_btn].is_toggle_on());

        return over_buttons;

    }

    void slider_action(bool on) {

        clr_select.set_active(on);

        float h = -(2 * on - 1) * height;
        
        if (on) {
            clr_select.changePos(name.Pos());
        }

        translate_y(frame, h);
        translate_y(name, h);
        
    }

    void update_interaction() {

        Interactable::update_interaction();
        name.update_interaction();

        for (auto& b : varibles) b.update_interaction();

        btn_pressed = false;
        for (int i = 0; i < nobuttons; i++) {
            buttons[i].update_interaction();
            if (clicked(buttons[i])) {
                btn_pressed = true;
                btn_pressedno = i;
            }
        }


        if (clicked(clr_select.track)) {
            buttons[color_btn].button_toggle_on = true;
        }

        if (btn_pressed) {
            if (btn_pressedno == color_btn) {
                slider_action(buttons[color_btn].is_toggle_on());
            }
        }
        
    }

    void draw() {
        name.draw();

        for (auto& b : varibles) b.draw();
        for (auto& t : texts) t.draw();
        for (auto& b : buttons) b.draw();

    }


    void translate_panel(glm::vec2 t) {
        
        translate(panel_span, t);
        translate(frame, t);
        translate(name, t);
        for (auto& v : varibles)
        {
            translate(v, t);
        }

        for (auto& b : buttons)
        {
            translate(b, t);
        }
    }


    void pnltranslate_y(float y) {
        translate_panel({ 0,y });

    }

    void Erase() {

        frame.Erase();
        name.Erase();

        for (auto& v : varibles)
        {
            v.Erase();
        }

        for (auto& btn : buttons)
        {
            btn.Erase();
        }
    }

};



struct DropDown : Interactable {
    std::vector <OptimizerPanel> panels;
    Button add_btn;
    glm::vec2 pos;

    DropDown(glm::vec2 pos) {
        this->pos = pos;

        glm::vec2 edges = { OptimizerPanel::width, OptimizerPanel::collaped_h };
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

        if (clicked(add_btn)) {
            float offset = add_btn.Edges().y;
            float gap = offset / 2;

            panels.emplace_back(add_btn.Pos() , OptimizerType::Plain);
            translate_y(add_btn, -(offset + gap));
        }

        for (int i = 0; i < panels.size(); i++) {
            auto& p = panels[i];

            p.update_interaction();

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
    }

    void Erase() {
        add_btn.Erase();

        for (auto& p : panels)
            p.Erase();

    }
};

