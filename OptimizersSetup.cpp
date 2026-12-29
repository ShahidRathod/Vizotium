#include "pch.h"
#include "parameters.h"
#include "Optimizer.h"

#include "Gaussian.h"
#include "OpenGLSetup.h"
#include "debug.h"

void update_MVP_n_send(GLuint loc);

extern ComplexNoise<grid_pow> noise;


enum class Color :int { Red, Green, blue };

#define STR_H(x) #x
#define LOG(x) std::cout<<STR_H(x)<<"  "<<x;

Gradient <grid_sz> gradient_obj;


CellPerspective cell_prespective_rndm_field(glm::vec3);


constexpr float min_gradeint = 0.05;

bool stopped = false;
bool shot = false;

using OptimizerT = Optimizer;


GLuint trial_program;
GLuint trial_mvpLoc;


std::vector<OptimizerT> optimizers;


void optimizer_setup() {


	trial_program = glCreateProgram();

	reader->compile_shader_for("trial", GL_VERTEX_SHADER, trial_program);
	reader->compile_shader_for("trial", GL_FRAGMENT_SHADER, trial_program);

	linkprogram(trial_program);

	trial_mvpLoc = glGetUniformLocation(trial_program, "MVP");
	//glUseProgram(trial_program);

}


void draw_all(bool cam_moving) {

	glUseProgram(trial_program);

	if (cam_moving) update_MVP_n_send(trial_mvpLoc);
	for (OptimizerT& op : optimizers) op.draw();

}

void new_optimizer(glm::vec3 pos) {

	//optimizers.emplace_back(OptimizerT{ pos ,OptimizerType::Momentum });
	//optimizers.emplace_back(OptimizerT{ pos ,OptimizerType::Rms });

	optimizers.emplace_back(OptimizerT{ pos ,OptimizerType::Plain });

	//optimizers.emplace_back(OptimizerT{ pos ,OptimizerType::Adam });
	//optimizers.emplace_back(OptimizerT{ pos ,OptimizerType::AdaGrad });

	//optimizers.emplace_back(OptimizerT{ pos });

	//optimizers[sz - 1].type = OptimizerType::AdaGrad;

	/*for (int i = 0; i < static_cast<int>(OptimizerType::COUNT); ++i) {

		OptimizerT op{ pos };
		op.type = static_cast<OptimizerType>(i);

		optimizers.push_back(std::move(op));
	}*/

}

void clear_all() {

	for (auto& op : optimizers) {

		CellPerspective cell = cell_prespective_rndm_field(op.start_pos);
		op.start_pos.y = cell.quad[0];
		op.clear_trail();

	}
}

void reset_all() {

	for (auto& op : optimizers) {
		op.clear_trail();		
	}

}

void update_all() {

	int i = 0;
	if (stopped && shot) return;

	for (OptimizerT& op : optimizers) {

		//dbg(op.avg_speed, op.avg_dis);
		op.update();

		i = (i + 1) % 3;
	}

	if (stopped) shot = true;

}

void check_all() {
	bool all_minima = true;
	for (auto& i : optimizers) {
		dbg(i.at_minima(), i.points_left, i.point_count);
	}
	dbg(all_minima);
}

//rndm_field.data=0000019C70CEE000
//mapped_ptr=	  0000019C70CEE000

constexpr double PI = 3.14159265358979323846;

void remove_all_optim() {
	for (auto& i : optimizers) {
		i.vbos[i.state].delete_buffer();
	}

	optimizers.clear();
}
