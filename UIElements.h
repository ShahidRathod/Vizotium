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


struct UIFrame : UiQuad {

    constexpr static int left = 0;
    constexpr static int top = 1;
    constexpr static int right = 2;
    constexpr static int bottom = 3;

    std::array<UiQuad, 4> border;
    float border_len = 1;

    UIFrame() {}



    void init_sides() {
        UiQuadData quad{ Pos(), Edges(), glm::vec4(0) };

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                glm::vec2 side_edge = Edges();
                side_edge[i] = border_len;
                side_edge *= 1 - 2 * j;

                border[2 * i + j].Pos() = j ? quad.top_right() : quad.Pos();
                border[2 * i + j].Edges() = side_edge;

            }
        }
    }

    UIFrame(UiQuadData recb, float border = 1) : UiQuad(recb) {
        border_len = border;

        for (int i = 0; i < 4; i++)
        {
            this->border[i] = UiQuadData{ glm::vec2(0), glm::vec2(0), glm::vec4(1) };
        }

        init_sides();
    }

    void changeBorderColor(glm::vec4 color) {
        for (int i = 0; i < 4; i++) {
            border[i].changeColor(color);
        }
    }

    void data_change_callback() override {
        init_sides();
    }

    void set_active(bool v) {
        UiQuad::set_active(v);
        set_active_all(border, v);
    }

    void Erase() {
        UiQuad::Erase();
        Erase_all(border);
    }
    
};


struct Label : UIFrame, TextField {

    using UIFrame::changePos;
    using UIFrame::changeEdges;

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

    void Erase() {
        UIFrame::Erase();
    }


    void set_active(bool a) {
        UIFrame::set_active(a);
        TextField::set_active(a);
    }

    void data_change_callback() override {
        UIFrame::data_change_callback();
        field = Data();
        init_render_spec();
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
        return Label::contains_cursor();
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


    bool is_toggle_on() {
        return is_toggle && button_toggle_on;
    }

};


struct ImgButton : Button {

    GLuint tex;
    int width, height, channels;

    glm::vec4 img_color = glm::vec4(1);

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

        std::string path = to8(text32);
        load_texture(path);

    }

    void draw() {
        if (is_active) {    
            initiate_texture_program( 0);
            uplaod_text_color(img_color); 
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
   
    bool inp_txt_changed = false;
    float default_quad_len_x;
    //bool is_resizable = false;

    TextInput() {}

    void revert() {
        changeText(prev_text);
        inp_txt_changed = false;
    }

    TextInput(std::string text) {
        changeText(text);
        prev_text = text32;
    }

    template<typename... Args>
    TextInput(Args... args) : Button(args...) {
        prev_text = text32;
        default_quad_len_x = Edges().x;
    }

    void changeText_callback() {


        float x = render_length_x(text32) * (Edges().y * (0.9) / font_height);
        
        dbg(iter.is_resizable, x, default_quad_len_x);
        if (x > default_quad_len_x) {
            changeEdges(glm::vec2(x, Edges().y));
        }
    }

    void enter_input() {



        taking_input = true;
        invert_color(text_clr);
        Color() = glm::vec4(1);
    }

    virtual void exit_input() {
        taking_input = false;
        inp_txt_changed = true;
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
        if (Button::contains_cursor()) { 
            // TextInput's contains cursr is overloaded
            // in Option selector we want to take input
            // when we clicked in TextInput's frame 
            Button::on_hover_enter();
            enter_input();
        }
        //dbg(taking_input);
    }

    void out_click() {        
        if (!taking_input) return;
        Button::exit();
        exit_input();
    }



    void update_interaction() {
        inp_txt_changed = false;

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

                //dbg(backspace_delay);
                PROCESS(KEY_BACKSPACE,

                    new_text.pop_back(); backspace_delay = 50,
                    delay(),
                    backspace_delay = 50);
            }

            utf8::utf8to32(
                chars_pressed.begin(), chars_pressed.end(),
                std::back_inserter(new_text));
            if (new_text != text32) changeText(new_text);
            //dbg(taking_input, to8(text32), to8(new_text),
                //chars_pressed);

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

        if (!text32.empty()) value = std::stof(to8(text32));
        else value = 0;

    }

    void revert() {
        TextInput::revert();
        parse_float_full(to8(text32), value);
    }

    void on_click() {
        if (taking_input) return;
        prev_text = text32;
        TextInput::on_click();
    }

    void changeText(std::string str) override {
        float parsed = 0.f;
        if (parse_float_full(str, parsed) || str.size()<=1) {
            value = parsed;
            dbg(value);
            TextInput::changeText(str);
        }
    }

    void changeText(std::u32string str) override {
        changeText(to8(str));
    }

    void exit_input() override {
        TextInput::exit_input();

        bool is_decimal = (text32.find(U'.') != std::u32string::npos);

        while (!text32.empty() && text32.back() == U'0') {
            text32.pop_back();
        }
        
        if (!text32.empty() && text32.back() == U'.') {
            text32.pop_back();
        }
        
        TextField::changeText(text32);

    }


    void change_value(float v) {
        TextInput::changeText(std::format("{:.4f}", v));
        //dbg((char)text32.back());
        value = v;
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

                if ((small.inp_txt_changed || large.inp_txt_changed)
                    && small.value >= large.value && condi) {

                    (small.inp_txt_changed ? small : large).revert();
                }
            };


        update_interaction_all(min_l, val_l, max_l);
        
        bound_check(min_l, max_l);

        bound_check(val_l, max_l, val_l.value != max_l.value);
        bound_check(min_l, val_l, val_l.value != min_l.value);


        if (min_l.inp_txt_changed ||
            max_l.inp_txt_changed ||
            val_l.inp_txt_changed) {
            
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

        draw_all(min_sep, val_l, max_sep, min_l, max_l);

        //glm::vec4 clr = min_l.Color();
        //dbg_iter(clr, 4);

    }

    void Erase() {
        Erase_all(back, bar, min_l, val_l, max_l);
    }

    void set_active(bool v) {
        set_active_all(v, back, bar, min_l, val_l, max_l);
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
        set_active(false);
    }

    bool contains_cursor() override {
        if (!frame.is_active) {
            sliding = false;
            return false;
        }
        return Track::contains_cursor();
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
        panel_on = v;
        Track::set_active(v);
        frame.set_active(v);
    }
};


