#pragma once

template <typename T>
bool clicked_final(T& elem) {

    if (elem.contains_cursor() && uistate.click) {
        uistate.click = 0;
        return true;
    }

    return false;

}

template <typename T>
bool clicked(T& elem) {

    return elem.contains_cursor() && uistate.click;

}

template< typename T>
void translate(T& elem, glm::vec2 t) {
    elem.changePos(elem.Pos() + t);
}

template< typename T>
void translate_x(T& elem, float x) {
    translate(elem, glm::vec2{ x,0 });
}


template< typename T>
void translate_y(T& elem, float y) {
    translate(elem, glm::vec2{ 0,y });
}



template<typename T>
void set_active_all(T& elems, bool a) {
    for (auto& e : elems) {
        e.set_active(a);
    }
}

template<typename T>
void draw_all(T& elems) {
    for (auto& e : elems) {
        e.draw();
    }
}

template<typename T>
void Erase_all(T& elems) {
    for (auto& e : elems) {
        e.Erase();
    }
}



template<typename T>
void update_interaction_all(T& elems) {
    for (auto& e : elems) {
        e.update_interaction();
    }
}

template<typename T>
static bool contains_cursor_all(T& elems, int& indx) {
    for (int i = 0; i < elems.size(); i++) {
        if (elems[i].contains_cursor()) {
            indx = i;
            return true;
        }
    }

    return false;
}


template<typename T>
static bool contains_cursor_all(T& elems) {
    int x;
    return contains_cursor_all(elems, x);
}

template<typename... Args>
void draw_all(Args&... args) {
    (args.draw(), ...);
}

template<typename... Args>
void Erase_all(Args&... args) {
    (args.Erase(), ...);
}

template<typename... Args>
void set_active_all(bool v, Args&... args) {
    (args.set_active(v), ...);
}

template<typename... Args>
void update_interaction_all(Args&... args) {
    (args.update_interaction(), ...);
}



template<typename T1 ,typename T2> 
bool coinside(T1& elem1,T2& elem2) {

    glm::vec2 corners[4];
    elem1.give_corner(corners);

    glm::vec2 other[4];
    elem2.give_corner(other);

    glm::vec2 low = glm::min(
        glm::min(other[0], other[1]),
        glm::min(other[2], other[3]));
    glm::vec2 high = glm::max(
        glm::max(other[0], other[1]),
        glm::max(other[2], other[3]));

    for (int c = 0; c < 4; c++) {
        if (UIbound(low, corners[c], high)) return true;
    }

    return false;
}