#include "pch.h"

#include "OpenGLSetup.h"
#include "textrender.h"
#include <vector>

constexpr int widgets_n = 30;

struct Rectangle {
	glm::vec2 pos;
	glm::vec2 edges;
	glm::vec4 color;

};


struct ButtonFn {
	bool set = false;
	void(*fn)(Button&);
	void call(Button& buttn) {
		if (set) fn(buttn);
	}
};

struct Button {
	Rectangle wid;
	std::string text;
	ButtonFn cursr_on;
	ButtonFn cursr_off;
	ButtonFn click;

};


PersistantVBO<widgets_n, Rectangle> widget_vbo;
int widget_size = 0;

GLuint widget_vao;
GLuint widget_program;
GLuint WprojectionLoc;

extern glm::mat4 projec;

void setup_widgets() {

	widget_vbo.init_buffer();
	widget_vbo.bind();

	widget_vbo.map_persistant();
	widget_vbo.map_coherent();
	widget_vbo.map_write();
	widget_vbo.upload_persistant();

	widget_vbo.map_full();

	if (!widget_vbo.data) {
		std::cerr << RED << "widget buffer mapping failed\n" << RESET;
		return;
	}

	widget_program = glCreateProgram();

	reader->compile_shader_for("widget", GL_VERTEX_SHADER, widget_program);
	reader->compile_shader_for("widget", GL_FRAGMENT_SHADER, widget_program);

	linkprogram(widget_program);

	WprojectionLoc = glGetUniformLocation(widget_program, "projection");

	glGenVertexArrays(1, &widget_vao);
	glBindVertexArray(widget_vao);

	widget_vbo.bind();

	int stride = sizeof(Rectangle);

	glVertexAttribPointer(
		0,
		2,
		GL_FLOAT,
		GL_FALSE,
		stride,
		(void*)0
	);

	glEnableVertexAttribArray(0);
	glVertexAttribDivisor(0, 1);

	glVertexAttribPointer(
		1,
		2,
		GL_FLOAT,
		GL_FALSE,
		stride,
		(void*)(2 * sizeof(float))
	);

	glEnableVertexAttribArray(1);
	glVertexAttribDivisor(1, 1);

	glVertexAttribPointer(
		2,
		4,
		GL_FLOAT,
		GL_FALSE,
		stride,
		(void*)(4 * sizeof(float))
	);

	glEnableVertexAttribArray(2);
	glVertexAttribDivisor(2, 1);

	glBindVertexArray(0);
}

int add_widget(Rectangle rec) {
	if (widget_size >= widgets_n) {
		std::cout << RED << "INCREASE : widgets_n\n" << RESET;
		return -1;
	}

	if (!widget_vbo.data) {
		std::cerr << RED << "widget buffer is not mapped\n" << RESET;
		return -1;
	}

	widget_vbo.data[widget_size] = rec;

	return widget_size++;
}


void draw_widgets() {

	if (widget_size == 0) return;

	glUseProgram(widget_program);
	glBindVertexArray(widget_vao);

	projec = glm::ortho(0.0f, winwidth, 0.0f, winheight);
	glUniformMatrix4fv(WprojectionLoc, 1, GL_FALSE, glm::value_ptr(projec));

	glDrawArraysInstanced(
		GL_TRIANGLES,
		0,
		6,
		widget_size);

	glBindVertexArray(0);

}


void UI_setup() {

	init_quad();
	init_font_face();
	init_character_textures();
	setup_text_program();

	setup_widgets();

	add_widget(Rectangle{
		{ 50.f, 50.f },
		{ 200.f, 60.f },
		{ 0.2f, 0.6f, 1.f, 0.8f }
		}
	);

	
}
