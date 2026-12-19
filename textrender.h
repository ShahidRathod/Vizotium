#pragma once

#include <ft2build.h>
#include FT_FREETYPE_H
#include <utf8cpp/utf8.h>
#include "unicode_chars.h"
#include "OpenGLSetup.h"
#include <map>

struct Character {
    unsigned int TextureID; // ID handle of the glyph texture
    glm::ivec2 Size;        // Size of glyph
    glm::ivec2 Bearing;     // Offset from baseline to left/top of glyph
    unsigned int Advance;   // Offset to advance to next glyph
    bool is_math = false;
};

std::map<char32_t, Character> Characters;

FT_Library ft;
FT_Face face;

float font_height;

void init_font_face() {

    if (FT_Init_FreeType(&ft)) {
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library"
            << std::endl;
    }

    FT_Error error = FT_New_Face(ft, "C:/Windows/Fonts/consola.ttf", 0, &face);

    if (error) {
        std::cerr << "ERROR::FREETYPE: Failed to load Consolas. Error: "
            << error << '\n';
    }

    FT_Set_Pixel_Sizes(face, 0, 48);
    font_height = face->size->metrics.height / 64;
}



void generate_texture(
    GLuint& texture, 
    unsigned char* data,
    int width,
    int rows,
    GLuint data_channel,
    GLuint gl_channel) {
   
    glGenTextures(1, &texture);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, gl_channel, width,
        rows, 0, data_channel, GL_UNSIGNED_BYTE,
        data);

    // set texture options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    //int width, height, nrChannels;
}


void init_character_textures() {

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction
    std::vector <char32_t> char_list;

    for (char32_t c = 0; c < 128; c++) char_list.push_back((char)c);

    auto make_char_tex = [](std::vector<char32_t>& lst,bool is_special) {

        for (auto& c: lst) {
            // load character glyph
            if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
                std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
                continue;
            }


            int width = face->glyph->bitmap.width;
            int rows = face->glyph->bitmap.rows;
            unsigned char* data = face->glyph->bitmap.buffer;

            // generate texture

            unsigned int texture;

            generate_texture(texture, data, width, rows, GL_RED, GL_RGB);


            // now store character for later use

            Character character = {
                texture,
                glm::ivec2(width, rows),
                glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
                face->glyph->advance.x ,is_special };

            Characters.insert(std::pair<char32_t, Character>(c, character));

            Characters[c];
        }
        
        };

    std::vector<char32_t> unicodes(unicode_chars.size());

    for (int i = 0; i < unicode_chars.size(); i++)
    {
        unicodes[i] = unicode_chars[i][0];
    }

    make_char_tex(char_list,false);
    make_char_tex(unicodes, true);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

}

GLuint text_program;
GLuint text_vao;

PersistantVBO<6, glm::vec4> quad_vbo;

void init_quad() {

    quad_vbo.init_buffer();
    quad_vbo.bind();

    // quad_vbo.map_persistant();
    // quad_vbo.map_coherent();
    // quad_vbo.map_write();

    quad_vbo.upload(GL_DYNAMIC_DRAW);
    // quad_vbo.map_full
}

GLuint text_colorLoc;
GLuint projectionLoc;
GLuint tex_typeLoc;

glm::mat4 projec;

GLuint font_textureLoc;
void setup_text_program() {

    text_program = glCreateProgram();

    reader->compile_shader_for("text", GL_VERTEX_SHADER, text_program);
    reader->compile_shader_for("text", GL_FRAGMENT_SHADER, text_program);

    linkprogram(text_program);

    text_colorLoc = glGetUniformLocation(text_program, "textColor");
    projectionLoc = glGetUniformLocation(text_program, "projection");
    font_textureLoc = glGetUniformLocation(text_program, "text");
    tex_typeLoc = glGetUniformLocation(text_program, "tex_type");

    glGenVertexArrays(1, &text_vao);
    glBindVertexArray(text_vao);

    glVertexAttribPointer(0, 4, GL_FLOAT, GL_TRUE, 4 * sizeof(float), nullptr);

    glEnableVertexAttribArray(0);
}

int render_len(std::u32string str) {
    int len = 0;
    for (char c : str) {
        len += (Characters[c].Advance) >> 6;
    }
    return len;
}

void initiate_texture_program(glm::vec3 color,int tex_type) {

    glUseProgram(text_program);
    glUniform3fv(text_colorLoc, 1, glm::value_ptr(color));
    glUniform1i(font_textureLoc, 0);
    glUniform1i(tex_typeLoc, tex_type);

    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projec));
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(text_vao);

}

void draw_texture(glm::vec2 pos,glm::vec2 edges,GLuint tex) {

    const glm::vec2 tl = pos + glm::vec2(0, edges.y);
    const glm::vec2 br = pos + edges;
    const glm::vec2 tr = pos + glm::vec2(edges.x, 0);

    glm::vec4 vertices[6] = {
        { tl, 0, 0 },
        { pos, 0, 1 },
        { tr, 1, 1 },
        { tl, 0, 0 },
        { tr, 1, 1 },
        { br, 1, 0 }
    };

    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

    // dbg_iter_multi((float*)quad_vbo.data, 4 * 6, 4);
    // character we want to render

    glBindTexture(GL_TEXTURE_2D, tex);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}





void RenderText(std::u32string text, glm::vec2 pos, glm::vec2 edge,
    glm::vec3 color) {

    
    // dbg(text);
   

    glm::vec2 tpos = pos + edge / 10.f;
    glm::vec2 tedge = edge - edge / 10.f;

    float scale = tedge.y / font_height;
    float rendr_len = render_len(text);
    float len = rendr_len * scale;

    if (len > tedge.x) {
        scale = tedge.x / rendr_len;
        len = rendr_len * scale;
    }

    tpos = pos + edge / 2.f - glm::vec2(len, font_height * scale / 2) / 2.f;
    projec = glm::ortho(0.0f, winwidth, 0.0f, winheight);

    quad_vbo.bind();

    initiate_texture_program(color, 0);

    // iterate through all characters

    for (char32_t& c : text) {

        // dbg(c, x, y);
        Character ch = Characters[c];

        float xpos = tpos.x + ch.Bearing.x * scale;
        float ypos = tpos.y - (ch.Size.y - ch.Bearing.y) * scale;

        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;

        // update VBO for each character
        // dbg_iter_multi((float*)(&vertices), 4 * 6, 4);
        // memcpy(quad_vbo.data, vertices, 6 * sizeof(glm::vec4));
        

        draw_texture(glm::vec2(xpos, ypos), glm::vec2(w, h), ch.TextureID);

        // now advance cursors for next glyph (note that advance is number of
        // 1/64 pixels)


        tpos.x += (ch.Advance >> 6) *
            scale; // bitshift by 6 to get value in pixels (2^6 = 64)
        // x += 50;
    }
}


