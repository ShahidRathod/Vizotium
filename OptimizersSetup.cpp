#include "pch.h"

#include "Gaussian.h"
#include "OpenGLSetup.h"
#include "debug.h"

void update_MVP_n_send(GLuint loc);

extern ComplexNoise<grid_pow> noise;

enum class OptimizerType : int {
	Plain, Adam, Rms, AdaGrad, Momentum, COUNT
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
constexpr float min_gradeint = 0.05;

bool stopped = false;
bool shot = false;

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

	glm::vec3 prev_accelartn[prev_pos_len] = { glm::vec3(0.0f) };
	glm::vec3 prev_pos[prev_pos_len] = { glm::vec3(0.0f) };

	int avg_indx = 0;

	glm::vec3 avg_acc_v = glm::vec3(0.f);
	glm::vec3 avg_pos = glm::vec3(0.f);

	glm::vec3 last_update = glm::vec3(0.f);

	float avg_acc_m = 0;
	float avg_dis = 0;

	glm::vec3 last_render_update = glm::vec3(0.f);
	glm::vec3 last_render_pos = glm::vec3(2.f); 

	// 2.f is always out of surface so when we inital postion cant be close 


	CellPerspective currnt_cell;

	// update formla variables do not confuse averages calculated 
	// for knowing at_minima 

	glm::vec3 moment = glm::vec3(0.f);
	float eta = 0.001f;
	float epsilon = 1e-8f;
	float beta_1 = 0.9f;   
	float beta_2 = 0.999f; 
	float gradient_accumultn = 0;
	float velocity = 0;
	float snd_moment = 0;
	int time_ = 0;

	float* currnt_data_ptr() { return (float*)vbos[state].data; }

	Optimizer(glm::vec3 init_pos) {

		//glerror("error before setup");


		glGenVertexArrays(1, &vao);

		currnt_cell = cell_prespective_rndm_field(init_pos);
		init_pos.y = currnt_cell.quad[0];
		start_pos = init_pos;

		position = init_pos;
		trail_pos = init_pos;

		type = OptimizerType::Adam;

		state = 0;
		TrailVbo& first_vbo = vbos[state];
		first_vbo.bind();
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
		return (point_count < prev_pos_len) ? point_count : prev_pos_len;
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

		glVertexAttribPointer (
			e2_layout,
			3,
			GL_FLOAT,
			GL_TRUE,
			sizeof(glm::vec3),
			(void*)(sizeof(glm::vec3))
		);

		glEnableVertexAttribArray(e2_layout);

		dbg(vbos[state].id);
		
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
			(point_count) * sizeof(glm::vec3));


		//glerror("re20 ");

		dst_vbo.map_full();
		//glerror("re21 ");

		src_vbo.delete_buffer(); // safely delete at last
		say(Reallocated);

		float* ptr_after_realloc = currnt_data_ptr();
		dbg(ptr_after_realloc);

		state = !state;

	}

	void send_position(glm::vec3& unit_update) {

		if (points_left <= 0) realloc_buffer();

		glm::vec3* data = vbos[state].data;
		float len = glm::length(unit_update - last_render_update);
		/*dbg(len, point_count, time_);
		dbg_iter(unit_update, 3);
		dbg_iter(last_render, 3);
		dbg_iter(trail_pos, 3);
		*/

		float moment_mag = glm::length(moment);
		float clur = glm::length(unit_update - last_render_update);

		if (clur <= 0.001 || (moment_mag<1 && avg_dis<=0.05)) {
			data[point_count - 1] = trail_pos;
			//say(optimised);
		}
		else {
			data[point_count] = trail_pos;

			if (point_count < 2 * grid_sz - 1) { 
				// after point_count = trail_sz*sz - 1 we keep 
				// updating the last element 
				point_count++;
				points_left--;
			}
			last_render_update = unit_update;
			say(unoptimised);
		}


		float* ptr_at_send_position = currnt_data_ptr();
		//dbg(ptr_at_send_position);
	}


	void update_avg_update(glm::vec3 unit_update) {

		avg_indx = (avg_indx + 1) % prev_pos_len;

		int Len = len();


		avg_pos -= prev_pos[avg_indx];
		avg_pos += trail_pos;

		prev_pos[avg_indx] = trail_pos;

		avg_dis = length(avg_pos - (float)Len * trail_pos);

		avg_acc_v -= prev_accelartn[avg_indx];

		glm::vec3 diff = last_update - unit_update;
		prev_accelartn[avg_indx] = diff;
		avg_acc_v += diff;

		avg_acc_m = glm::length(avg_acc_v) / Len;

		last_update = unit_update;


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
		avg_acc_v = glm::vec3(0);
		avg_acc_m = 0;
		for (int i = 0; i < prev_pos_len; i++) prev_accelartn[i] = glm::vec3(0);
		points_left += point_count;
		point_count = 0;
		gradient_accumultn = 0;
		velocity = 0;
		snd_moment = 0;
		moment = glm::vec3(0.f);
		time_ = 0;
		last_render_update = glm::vec3(0.f);

	}

	bool at_minima() {
		return len() >= prev_pos_len && avg_acc_m <= 10e-4 && avg_dis < 0.1;
	}

	glm::vec3 update_directn() {
		

		currnt_cell = cell_prespective_rndm_field(trail_pos);
		glm::vec3 gradeint = currnt_cell.gradient();
		//dbg_iter(gradeint, 3);

		float dot = glm::dot(gradeint, gradeint);

		if (type == OptimizerType::AdaGrad ||
			type == OptimizerType::Rms ||
			type == OptimizerType::Adam) {
			
			gradient_accumultn += dot;

		}

		float beta = (type == OptimizerType::Adam) ? beta_1 : 0.9f;
		if (type == OptimizerType::Rms ) {

			velocity =
				velocity * beta +
				(1 - beta) * dot;
		}

		if (type == OptimizerType::Adam) {
			moment = beta * moment + (1 - beta) * gradeint;
			velocity =
				velocity * beta_2 +
				(1 - beta_2) * dot;
		}
		
		moment = beta_1 * moment + gradeint;
		

		switch (type)
		{

		case OptimizerType::Plain:
		case OptimizerType::AdaGrad:
		case OptimizerType::Rms:
			return gradeint;
		case OptimizerType::Adam:
		case OptimizerType::Momentum:
			return moment;
		default:
			break;
		}
	}


	float update_magnitude() {
		time_++;
		switch (type) {

		case OptimizerType::Plain:
		case OptimizerType::Momentum:
			return eta;

		case OptimizerType::AdaGrad:

			return eta /
				(sqrtf(gradient_accumultn) + epsilon);

		case OptimizerType::Rms:

			return eta /
				(sqrtf(velocity) + epsilon);

		case OptimizerType::Adam: {
			float v_correction =
				1.0f - powf(beta_2, (float)time_);
			float m_correction =
				1.0f - powf(beta_1, (float)time_);

			float v_hat = velocity / v_correction;
			float mag = eta / (sqrtf(v_hat) + epsilon);

			
			return mag / m_correction;
		}

		default:
			return eta;

		}


	}


	void update() {

		glm::vec3 update = update_directn();
		float mag = update_magnitude();
		glm::vec3 new_pos = trail_pos - mag * update;

		if (is_at_surface(new_pos)) {

			trail_pos = new_pos;
			CellPerspective new_cell = cell_prespective_rndm_field(trail_pos);
			glm::vec3 normal = new_cell.normal();
			trail_pos -= glm::proj(new_cell.relative, normal);

			if (stopped && !shot) {
				std::cout << "\n";
				dbg_iter(new_pos - trail_pos, 3);
				dbg_iter(trail_pos, 3);
				dbg_iter(update, 3);
				dbg_iter(moment, 3);
				dbg(mag, gradient_accumultn, velocity, time_);
				float moment_mag = glm::length(moment);
				dbg(avg_dis, moment_mag);
			}

			glm::vec3 unit_update = glm::normalize(update);
			send_position(unit_update);
			update_avg_update(unit_update);

		}

	}
};

constexpr int trail_size = grid_sz / 2;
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

	optimizers.emplace_back(OptimizerT{ pos });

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
	for (auto&  i : optimizers) {
		i.vbos[i.state].delete_buffer();
	}

	optimizers.clear();
}