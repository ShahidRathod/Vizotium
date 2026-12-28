#pragma once

#include "UIrender.h"

struct Ratio {
    std::vector<float> values;
    float scale;

    Ratio() {}

    void normalize() {
        scale = std::accumulate(values.begin(), values.end(), 0.f);
        for (auto& i : values) i /= scale;
    }

    Ratio(std::vector<float> v) {
        values = v;
        normalize();
        dbg_iter_sz(values);
    }

    Ratio(std::initializer_list<float> v) {
        values = v;
        normalize();
    }

    float& operator[](size_t i) { return values[i]; }

    float sum() {
        return scale;
    }

    Ratio(const Ratio&) = default;
    Ratio(Ratio&&) noexcept = default;

    Ratio operator+ (const Ratio& r) {
        for (auto& i : r.values) values.push_back(i);
        return Ratio{ std::move(values) };
    }

    Ratio operator* (int m) {
        int new_size = values.size() * m;
        std::vector<float> new_vals(new_size);

        for (int i = 0; i < new_size; i++)
            new_vals[i] = values[i % values.size()];

        //dbg_iter(new_vals, new_size);

        return Ratio{ new_vals };
    }
};
void add_padding(UiQuadData& quad,float pad) {
    glm::vec2 padding(pad);
    quad.edges -= padding;
    quad.pos += padding;

}

UiQuadData give_padded(UiQuadData quad,float pad) {
    add_padding(quad,pad);
    return quad;
}

struct Layout {

    Ratio hori, verti;
    UiQuadData currnt_quad;
    UiQuadData parent_quad;

    Layout() {}

    int h_sz, v_sz, currnt_indx = 0;
    bool first_iter = true;

    
    void reset() {
        first_iter = true;
        currnt_quad.pos = parent_quad.pos;
        currnt_indx = 0;
    }

    void reset_pos(glm::vec2 pos) {
        parent_quad.pos = pos;
        reset();
    };

    Layout(Ratio h, Ratio v, UiQuadData p_quad) :
        hori(h),
        verti(v),
        parent_quad(p_quad)
    {
        h_sz = hori.values.size();
        v_sz = verti.values.size();
        reset();
    }
    

    glm::vec2 full_frame_edge(float dimen) {
        float height = verti.sum();
        float width = hori.sum();
        return { width,height };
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

    Layout(std::initializer_list<float> h,
        std::initializer_list<float> v,
        glm::vec2 pos,float dimen
    ) : 
        hori(h),
        verti(v),
        parent_quad({pos,full_frame_edge(dimen),glm::vec4(0)})
    {
        h_sz = hori.values.size();
        v_sz = verti.values.size();
        reset();
    }

    void operator=(const Layout& other){

        verti.values = std::move(other.verti.values);
        hori.values = std::move(other.hori.values);
        h_sz = hori.values.size();
        v_sz = verti.values.size();

        currnt_quad = other.currnt_quad;
        parent_quad = other.parent_quad;

        reset();
    }

    UiQuadData iterate() {

        if (first_iter) {
            currnt_quad.edges =
                parent_quad.edges *
                glm::vec2(hori[currnt_indx], verti[currnt_indx]);
            currnt_quad.color = parent_quad.color; 
            // by default color same as parent
            first_iter = false;
        }
        else {

            auto shift_currnt = [&](int k, int indx) {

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

    UiQuadData get_to(int i, int j) {
        reset();
        return iterate_n(i + j * h_sz + 1);
    }


    template<typename T>
    void interate_n_apply(T& elem,int n = 1) {

        UiQuadData data = iterate_n(n);
        elem.changePos(data.pos);
        elem.changeEdges(data.edges);
        elem.changeColor(data.color);
    }


    template<typename T>
    void iterate_apply_pos(T& elem) {
        elem.changePos(iterate().pos);
    }

    template<typename T,typename... Args>
    void iterate_apply_pos(T& elem,Args&... args) {
        iterate_apply_pos(elem);
        iterate_apply_pos(args...);
    }
};


