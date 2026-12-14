#include "pch.h"

//#include "OpenGLSetup.h"
#include "textrender.h"


constexpr int widgets_n = 100;


struct UiQuadData {
    glm::vec2 pos = VEC(0,2);
    glm::vec2 edges = VEC(0, 3);
    glm::vec4 color = VEC(0, 4);

    bool contains_cursor() {
        return bound(pos, uistate.mouse_pos, pos + edges);
    }
};



PersistantVBO<widgets_n, UiQuadData> widget_vbo;

int widget_size = 0;


GLuint widget_vao;
GLuint widget_program;
GLuint WprojectionLoc;


void setup_widgets() {

    widget_vbo.init_buffer();
    widget_vbo.bind();

    widget_vbo.map_persistant();
    widget_vbo.map_coherent();
    widget_vbo.map_write();
    widget_vbo.upload_persistant();

    widget_vbo.map_full();


    widget_program = glCreateProgram();

    reader->compile_shader_for("widget", GL_VERTEX_SHADER, widget_program);
    reader->compile_shader_for("widget", GL_FRAGMENT_SHADER, widget_program);

    linkprogram(widget_program);

    WprojectionLoc = glGetUniformLocation(widget_program, "projection");

    glGenVertexArrays(1, &widget_vao);
    glBindVertexArray(widget_vao);

    widget_vbo.bind();

    int stride = sizeof(UiQuadData);

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadData, pos)
    );

    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadData, edges)
    );

    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);

    glVertexAttribPointer(
        2, 4, GL_FLOAT, GL_FALSE,
        stride, (void*)offsetof(UiQuadData, color)
    );

    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

}


void draw_widgets() {

    if (widget_size == 0) return;

    glUseProgram(widget_program);
    glBindVertexArray(widget_vao);

    glUniformMatrix4fv(
        projectionLoc,
        1,
        GL_FALSE,
        glm::value_ptr(projec)
    );

    glDrawArraysInstanced(
        GL_TRIANGLES,
        0,
        6,
        widget_size
    );

}


struct UiQuad {

    int indx = -1;

    UiQuad() {}

    UiQuad(UiQuadData recb) {

        if (widget_size >= widgets_n) {
            throw std::length_error("INCREASE : widgets_n");
        }

        indx = widget_size;

        widget_vbo.data[widget_size] = recb;
        widget_size++;
        dbg(indx);
        //dbg_iter(Color(), 4);

    }

    glm::vec2& Pos() { return widget_vbo.data[indx].pos; }
    glm::vec2& Edges() { return widget_vbo.data[indx].edges; }
    glm::vec4& Color() { return widget_vbo.data[indx].color; }

    void changePos(glm::vec2 v) { Pos() = v; }
    void changeEdges(glm::vec2 v) { Edges() = v; }
    void changeColor(glm::vec4 v) { Color() = v; }

    UiQuadData& Data() {
        return widget_vbo.data[indx];
    }

    virtual bool contains_cursor() {
        return Data().contains_cursor();
    }

    virtual void draw() {};

};


struct UiBorder {

    constexpr static int left = 0;
    constexpr static int top = 1;
    constexpr static int right = 2;
    constexpr static int bottom = 3;


    UiQuad sides[4];
    glm::vec2 corner;
    float border_len;

    UiBorder() {}

    void changeBorderColor(glm::vec4 color) {
        for (int i = 0; i < 4; i++) {
            sides[i].changeColor(color);
        }
    }


    void changePos(glm::vec2 pos) {

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                sides[2 * i + j].changePos(pos + (float)j * corner);

            }
        }
    }

 

    UiBorder(glm::vec2 pos,glm::vec2 corner_, float border) {

        corner = corner_;
        border_len = border;

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {

                glm::vec2 side_edge = corner;
                side_edge[i] = border_len;
                side_edge *= 1 - 2 * j;

                sides[2*i + j] = UiQuad(
                    UiQuadData{
                        pos + (float)j * corner,
                        side_edge,
                        glm::vec4(1.0f)
                    }

                );
            }
        }
    }
};


struct UIFrame : UiQuad, UiBorder {
    
    UIFrame() {}

    UIFrame(UiQuadData recb,float border = 1) :
        UiBorder(recb.pos, recb.edges, border),
        UiQuad(recb) {
    }

    void ChangePos(glm::vec2 pos) {
        UiQuad::changePos(pos);
        UiBorder::changePos(pos);
    }

};


struct Ratio {
    std::vector <float> values;

    void normalize() {
        float sum = std::accumulate(values.begin(), values.end(), 0.f);
        for (auto& i : values) i /= sum;
    }

    Ratio(std::vector<float> v) {
        values = v;
        normalize();
    }


    Ratio(std::initializer_list<float> v) {
        values = v;
        normalize();
    }

    float& operator[](size_t i) { return values[i]; }


    Ratio(Ratio& r) {
        values = r.values;
    }


    Ratio(Ratio&& r) {
        values = std::move(r.values);
    }


    Ratio operator* (int m) {


        int new_size = values.size() * m;
        std::vector<float> new_vals(new_size);

        for (int i = 0; i < new_size; i++) 
        {
            new_vals[i] = values[i % values.size()];
        }

        dbg_iter(new_vals, new_size);

        return Ratio{ new_vals };
    }
};


struct Layout {

    Ratio hori, verti;
    UiQuadData currnt_quad;
    UiQuadData parent_quad;

    int h_sz, v_sz, currnt_indx = 0;
    bool first_iter = true;
    

    void reset() {
        first_iter = true;
        currnt_quad.pos = parent_quad.pos;
        currnt_indx = 0;
    }

    Layout(Ratio h,Ratio v,UiQuadData p_quad) :
        hori(h),
        verti(v),
        parent_quad(p_quad)
    {
        h_sz = hori.values.size();
        v_sz = verti.values.size();
        reset();
    }

    Layout(std::initializer_list<float> h,
        std::initializer_list<float> v,
        UiQuadData p_quad
    ) :
        hori(h),
        verti(v),
        parent_quad(p_quad)
    {
        h_sz = hori.values.size();
        v_sz = verti.values.size();
        reset();
    }

 
    UiQuadData iterate() {

        if (first_iter) {
            currnt_quad.edges =
                parent_quad.edges *
                glm::vec2(hori[currnt_indx], verti[currnt_indx]);
            first_iter = false;
        }
        else {

            auto shift_currnt = [&](int k,int indx) {

                currnt_quad.pos[k] += currnt_quad.edges[k];
                currnt_quad.edges[k] =
                    (k ? verti : hori)[indx] * parent_quad.edges[k];

                };


            shift_currnt(0, currnt_indx % h_sz);

            if (currnt_indx % h_sz == 0) {
                currnt_quad.pos.x = parent_quad.pos.x;
                shift_currnt(1, currnt_indx % v_sz);
            }

        }

        currnt_indx++;
        currnt_indx %= (h_sz * v_sz);
        return currnt_quad;
    }

    UiQuadData iterate_n(int n) {
        for (int i = 0; i < n; i++) iterate();
        return currnt_quad;
    }

    UiQuadData get_to(int i,int j) {
        reset();
        return iterate_n(i + j * h_sz + 1);
    }

};


struct TextField {
    std::string text;
    glm::vec4 text_clr = glm::vec4(1);
    UiQuadData field; // where the text is displayed 

    TextField() {}
    TextField(
        UiQuadData recb,
        std::string str,
        glm::vec4 t_clr = glm::vec4(1)) :
        text(str),
        text_clr(t_clr),
        field(recb) {
    }

    // Text is rendered independently of any box. A TextField can therefore
    // be drawn on its own when a box is already present around it.
    void draw() {
        RenderText(text, field.pos, field.edges, text_clr);
    }

    void ChangePos(glm::vec2 pos) {
        field.pos = pos;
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

        dbg(font_height);
    }

    void draw() {
        TextField::draw();
    }

    void ChangePos(glm::vec2 pos) {
        UIFrame::ChangePos(pos);
        TextField::ChangePos(pos);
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

    virtual void update_interaction() {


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

    Button() {}

    bool contains_cursor() {
        return Label::contains_cursor();
    }

    template<typename... Args>
    Button(Args... args) : Label(args...) {
        changeBorderColor(glm::vec4(0.7, 0.7, 0.7, 1));
    }


    void on_hover_enter() {
        Color() = on_color;
        changeBorderColor(glm::vec4(1));
    }

    void exit() {
        Color() = button_clr;
        changeBorderColor(glm::vec4(0.7, 0.7, 0.7, 1));

    }

    void on_click() {
    }

};

void invert_color(glm::vec4& color) {
    for (int i = 0; i < 3; i++)
    {
        color[i] = 1 - color[i];
    }
}

struct TextInput : Button {

    glm::vec4 clr_temp;
    bool taking_input = false;
    inline static int backspace_delay = 50;

    TextInput() {}

    template<typename... Args>
    TextInput(Args... args) : Button(args...) {

        on_color = glm::vec4(1, 1, 1, 0.8);
        changeBorderColor(glm::vec4(0));
    }

    void on_hover_enter() {
        changeBorderColor(glm::vec4(1));
    }

    void exit() {
        changeBorderColor(glm::vec4(0));
    }

    void on_click() {
        if (taking_input) return;
        Button::on_hover_enter();
        invert_color(text_clr);
        taking_input = true;
        dbg(taking_input);
    }

    void out_click() {
        if (!taking_input) return;
        Button::exit();
        invert_color(text_clr);
        taking_input = false;
        changeBorderColor(glm::vec4(0));
        dbg(taking_input);
    }

    void update_interaction() {

        Button::update_interaction();
        auto delay = [&]() {
            backspace_delay--;
            if (backspace_delay <=0 ) {
                text.pop_back();
                backspace_delay = 5;
            }
            };

        if (taking_input) {

            if (text.size() != 0) {
                dbg(backspace_delay);
                PROCESS(KEY_BACKSPACE,

                    text.pop_back();backspace_delay = 50,
                    delay(),
                    backspace_delay = 50);
            }

            text += chars_pressed;
            //dbg(taking_input, text, chars_pressed);

            PROCESS(KEY_ESCAPE,
                out_click();say(KEY_ESC_IN_input),
                nofn(),
                nofn());
        }
    }
};

struct Slider : Interactable {

    UIFrame back;
    UiQuadData track;
    Button thumb;

    TextInput min_l, val_l, max_l;

    std::string var_name;
    float val = 0;

    static constexpr float track_thickness = 5;
    static constexpr float slider_thikness = 10 * track_thickness;

    Slider(std::string name, glm::vec2 pos_, float len) {

        var_name = name + " : ";
        back = UIFrame(UiQuadData{
            pos_,
            { len, slider_thikness },
            button_clr }
            );

        float thumb_size = 4;

        Layout base_layout(
            Ratio{ 1 },
            Ratio{ 1,1.5 },
            back.Data()
        );

        track = base_layout.iterate();

        UiQuadData button_frame = track;
        button_frame.edges.x = button_frame.edges.y;

        thumb = Button{ button_frame,"" };

        Layout labels_layout(
            Ratio{ 3, 1,3,1,3 },
            Ratio{ 1 },
            base_layout.iterate());


        min_l = Label(labels_layout.iterate(), " < ");
        val_l = Label(labels_layout.iterate(), name + " : ");
        max_l = Label(labels_layout.iterate(), " < ");


    }

    void on_hover_enter() {
        thumb.on_hover_enter();
    }

    void exit() {
        thumb.exit();
    }

    bool contains_cursor() {

        dbg(thumb.contains_cursor(), track.contains_cursor());

        return (thumb.contains_cursor() || track.contains_cursor()) ||
            (was_cursr_in && uistate.mouse_on);

    }

    void on_interaction() {

        if (was_cursr_in && is_cursr_in && uistate.mouse_on) {
            float thumb_x = thumb.Edges().x;

            float min = track.pos.x;
            float max = min + track.edges.x - thumb_x;
            glm::vec2 new_pos = thumb.Pos();

            new_pos.x = glm::clamp(uistate.mouse_pos.x - thumb_x / 2, min, max);
            thumb.ChangePos(new_pos);

            val = (new_pos.x - min) / (max - min);
            val_l.text = var_name + std::format("{:.3f}", val);

            dbg(val);

        }
    }

    void draw() {

        thumb.draw();
        val_l.draw();

    }

};

std::vector<Button> buttons;
std::vector<Slider> sliders;

TextInput input;

UiQuadData d;

void UI_setup() {

    init_quad();
    init_font_face();
    init_character_textures();
    setup_text_program();
    setup_widgets();

    /*uttons.emplace_back(
        UiQuadData{
            { 0.f, 0.f },
            { 200.f, 60.f },
            button_clr
        }, "Mouse Here");
      */ 

    /*sliders.emplace_back(
        "x",
        glm::vec2{ 600, 300 },
        300
    );*/

    /*UiBorder({10.f, 600.f},
        { 50.f, 50.f },
        1);*/

    UiQuadData d = UiQuadData{ { 200,200 },{ 200,100 },{ 1,0,0,1 } };

    //UiQuad q{ d }; red patch made for border testing 

    constexpr int h = 4;
    constexpr int v = 2;

    Ratio r = Ratio{ 2,1 } * 2;

    dbg_iter(r.values, r.values.size());

    Layout k1(
        Ratio{ 1,1,2,2 },
        r,
        d
    );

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

    input = TextInput(UiQuadData{
        { 0,0 },
        { 300,50},
        button_clr },
        "text");


}


void render_ui() {

    draw_widgets();

    for (auto& b : buttons) {
        b.draw();
    }

    for (auto& s : sliders) {
        s.draw();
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

    input.update_interaction();
}