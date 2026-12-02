#include "pch.h"

#include "Gaussian.h"
#include "OpenGLSetup.h"
#include "debug.h"

void update_MVP_n_send(GLuint loc);

extern ComplexNoise<grid_pow> noise;

enum class OptimizerType : int {
	Plain, Adam, Rms, COUNT
};

#define STR_H(x) #x
#define LOG(x) std::cout<<STR_H(x)<<"  "<<x;

constexpr int e1_layout = 1;
constexpr int e2_layout = 2;

Gradient <grid_sz> gradient_obj;


CellPerspective cell_prespective_rndm_field(glm::vec3);

glm::vec3 add_polygn_gradient(float inc ,glm::vec3 pos) {
	
	CellPerspective cell = cell_prespective_rndm_field(pos);

	glm::vec3 cell_edge_x, cell_edge_z;
	cell.get_edges(cell_edge_x, cell_edge_z);


	float edge_len_x = glm::dot(cell_edge_x, cell.relative) + inc;
	float edge_len_z = glm::dot(cell_edge_z, cell.relative) + inc;

	std::cout
		<< "edge_len_x " << edge_len_x
		<< "edge_len_z " << edge_len_z;

	glm::vec3 new_pos =
		cell.origin
		- cell_edge_x * edge_len_x
		- cell_edge_z * edge_len_z;
	
	return new_pos;
}

glm::vec3 place_on_surface(glm::vec3 pos) {
	return add_polygn_gradient(0, pos);
}

constexpr int prev_pos_len = 20;
constexpr float min_gradeint = 0.01;

template <int trail_sz>
struct Optimizer {
	OptimizerType type;

	using TrailVbo = PersistantVBO<trail_sz, glm::vec3>;

	TrailVbo vbos[2];
	GLuint vao;

	glm::vec3 position;
	glm::vec3 start_pos;
	glm::vec3 trail_pos;

	int points_left;
	int point_count;
	bool state = 0;

	glm::vec3 prev_gradients[prev_pos_len] = { glm::vec3(0.0f) };
	glm::vec3 prev_pos[prev_pos_len] = { glm::vec3(0.0f) };

	int avg_indx = 0;

	glm::vec3 avg_gradient = glm::vec3(0.f);
	glm::vec3 avg_pos = glm::vec3(0.f);

	glm::vec3 prev_gradinet = glm::vec3(0.f);

	float avg_speed = 0;
	float avg_dis = 0;

	Optimizer(glm::vec3 init_pos) {

		//glerror("error before setup");
		glGenVertexArrays(1, &vao);

		CellPerspective cell = cell_prespective_rndm_field(init_pos);
		init_pos.y = cell.quad[0];
		start_pos = init_pos;

		position = init_pos;
		trail_pos = init_pos;
		

		state = 0;
		TrailVbo& first_vbo = vbos[state];
		vbo_setup(first_vbo);
		first_vbo.upload_persistant(trail_sz);
		first_vbo.map_full();

		points_left = trail_sz;
		point_count = 0;
		/*for (int i = 0; i < trail_sz; i++) {
			position += glm::vec3(0.01, 0.01, 0.01);
			send_position();
		}*/

	}

	/*~Optimizer() {
		vbos[state].delete_buffer();
	}*/

	int len() {
		return (point_count < prev_pos_len)? point_count : prev_pos_len;
	}

	void vbo_setup(TrailVbo& vbo) {

		//glerror("e21 ");

		vbo.init_buffer();
		vbo.bind();

		
		vbo.map_coherent();
		vbo.map_write();
		vbo.map_persistant();
		
		glBindVertexArray(vao);
		//glerror("e26 ");

		glVertexAttribPointer(
			e1_layout,
			3,
			GL_FLOAT,
			GL_TRUE,
			sizeof(glm::vec3),
			(void*)0
		);


		glVertexAttribDivisor(e1_layout, 1);
		glVertexAttribDivisor(e2_layout, 1);

		glEnableVertexAttribArray(e1_layout);

		glVertexAttribPointer(
			e2_layout,
			3,
			GL_FLOAT,
			GL_TRUE,
			sizeof(glm::vec3),
			(void*)(sizeof(glm::vec3))
		);
		
		glEnableVertexAttribArray(e2_layout);
		

		//glerror("e27 ");

	}



	void realloc_buffer() {

		TrailVbo& src_vbo = vbos[state];
		TrailVbo& dst_vbo = vbos[!state];
		dst_vbo = TrailVbo{};


		/*for (int i = 0;i < point_count;i++) {
			glm::vec3 vec = src_vbo.data[i];
			std::cout << "src ";
			for (int i = 0; i < 3;i++) {
				std::cout << vec[i] << " ";
			}
			std::cout << "\n";
		}*/

		//dbg(state);

		//glerror("re16 ");

		vbo_setup(dst_vbo);
		//glerror("re18 ");
		
		dst_vbo.upload_persistant(point_count + trail_sz);
		points_left = trail_sz;

		//glerror("re19 ");

		//dbg(src_vbo.id, dst_vbo.id);
		glBindBuffer(GL_COPY_READ_BUFFER, src_vbo.id);
		glBindBuffer(GL_COPY_WRITE_BUFFER, dst_vbo.id);


		glCopyBufferSubData(
			GL_COPY_READ_BUFFER,
			GL_COPY_WRITE_BUFFER,
			0,
			0,
			(point_count) * sizeof(glm::vec3)) ;

	
		//glerror("re20 ");

		dst_vbo.map_full();
		//glerror("re21 ");

		state = !state;
		src_vbo.delete_buffer(); // safely delete at last

	}

	void send_position(glm::vec3& unit_gradeint) {

		
		if (points_left <= 0 && point_count<=2*trail_sz) realloc_buffer();

		TrailVbo& currnt_vbo = vbos[state];

		if (glm::length(unit_gradeint - prev_gradinet) > 0.001) {
			currnt_vbo.data[point_count] = trail_pos;
			point_count++;
			points_left--;
		}
		else {
			currnt_vbo.data[point_count - 1] = trail_pos;
		}

	}


	void update_avg_gradeint(glm::vec3 gradeint) {
		
		avg_indx = (avg_indx + 1) % prev_pos_len;

		int Len = len();


		avg_pos -= prev_pos[avg_indx];

		avg_pos += trail_pos;
		prev_pos[avg_indx] = trail_pos;

		avg_dis = length(avg_pos - (float)Len * trail_pos);

		avg_gradient -= prev_gradients[avg_indx];

		glm::vec3 diff = prev_gradinet - gradeint;
		prev_gradients[avg_indx] = diff;
		avg_gradient += diff;

		avg_speed = glm::length(avg_gradient) / Len;

		prev_gradinet = gradeint;
		

	}

	void draw() {

		//for (int i = 0; i < point_count; i++) std::cout << vbos[state].data[i].x << "  ";
		glBindVertexArray(vao);

		//dbg(point_count);

		if (point_count < 2) return;

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glDrawArraysInstanced(
			GL_TRIANGLE_STRIP,
			0,
			4,              // 4 vertices per instance: a quad per trail segment
			point_count - 1); // one instance per segment, not per point

		glDisable(GL_BLEND);
	}

	void clear_trail() {

		position = start_pos;
		trail_pos = start_pos;
		avg_indx = 0;
		avg_gradient = glm::vec3(0);
		avg_speed = 0;
		for (int i = 0; i < prev_pos_len; i++) prev_gradients[i] = glm::vec3(0);
		points_left += point_count;
		point_count = 0;

	}

	bool at_minima() {
		return len() >= prev_pos_len && avg_speed <= 10e-4 && avg_dis < 0.1;
	}

	
};

constexpr int trail_size = 500;
using OptimizerT = Optimizer<trail_size>;


GLuint trial_program;
GLuint trial_mvpLoc;



std::vector<OptimizerT> optimizers;

void optimizer_setup() {
	

	trial_program = glCreateProgram();

	reader->compile_shader_for("trial", GL_VERTEX_SHADER, trial_program);
	reader->compile_shader_for("trial", GL_FRAGMENT_SHADER, trial_program);

	linkprogram(trial_program);

	trial_mvpLoc = glGetUniformLocation(trial_program, "MVP");
	glUseProgram(trial_program);
	
}


void draw_all(bool inp) {

	glUseProgram(trial_program);

	if (inp) update_MVP_n_send(trial_mvpLoc);
	for (OptimizerT& op : optimizers) op.draw();

}

void new_optimizer(glm::vec3 pos) {

	optimizers.push_back(std::move(OptimizerT{ pos }));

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
	
	for (OptimizerT& op : optimizers) {

		//dbg(op.avg_speed, op.avg_dis);
		
		if (op.at_minima()) continue;
		
		CellPerspective cell = cell_prespective_rndm_field(op.trail_pos);

		glm::vec3 unit_gradeint =  cell.gradient();

		glm::vec3 new_pos = op.trail_pos - 0.001f * unit_gradeint;
		
		if (is_at_surface(new_pos)) {
			op.trail_pos = new_pos;
			CellPerspective new_cell = cell_prespective_rndm_field(op.trail_pos);
			
			if (new_cell.xi != cell.xi || new_cell.yi != cell.yi) {

				glm::vec3 normal = new_cell.normal();
				op.trail_pos -= glm::proj(new_cell.relative, normal);
				
			}

			op.send_position(unit_gradeint);
			op.update_avg_gradeint(unit_gradeint);

		}

		i = (i + 1) % 3;
	}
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
	for (auto&  i : optimizers) {
		i.vbos[i.state].delete_buffer();
	}

	optimizers.clear();
}