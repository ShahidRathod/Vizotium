#pragma once

#include "pch.h"
#include "parameters.h"
#include "OpenGLSetup.h"
#include "debug.h"

CellPerspective cell_prespective_rndm_field(glm::vec3);

extern bool stopped;
extern bool shot;

constexpr int e1_layout = 1;
constexpr int e2_layout = 2;

constexpr int prev_pos_len = 20;
constexpr int trail_size = 2 * grid_sz;

struct Optimizer {
	OptimizerType type;

	using TrailVbo = PersistantVBO<trail_size, glm::vec3>;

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

	OptimizerParams params;
	glm::vec3 G = glm::vec3(0.f);
	glm::vec3 velocity = glm::vec3(0.f);
	float snd_moment = 0;
	int time_ = 0;

	float* currnt_data_ptr() { return (float*)vbos[state].data; }

	Optimizer(glm::vec3 init_pos, OptimizerType t) {

		//glerror("error before setup");


		glGenVertexArrays(1, &vao);

		currnt_cell = cell_prespective_rndm_field(init_pos);
		init_pos.y = currnt_cell.quad[0];
		start_pos = init_pos;

		position = init_pos;
		trail_pos = init_pos;
		//test_type
		type = t;

		state = 0;
		TrailVbo& first_vbo = vbos[state];
		first_vbo.bind();
		vbo_setup(first_vbo);
		first_vbo.upload_persistant(trail_size);
		first_vbo.map_full();

		points_left = trail_size;
		point_count = 0;
		/*for (int i = 0; i < trail_size; i++) {
			position += glm::vec3(0.01, 0.01, 0.01);
			send_position();
		}*/

		if (type == OptimizerType::AdaGrad) params.eta = 0.01;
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

		glVertexAttribPointer(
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

		dst_vbo.upload_persistant(point_count + trail_size);
		points_left = trail_size;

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

		/*dbg(len, point_count, time_);
		dbg_iter(unit_update, 3);
		dbg_iter(last_render, 3);
		dbg_iter(trail_pos, 3);
		*/

		float moment_mag = glm::length(moment);
		float clur = glm::length(unit_update - last_render_update);

		if (point_count > 10 &&
			(clur <= 0.05 || (moment_mag < 1 && avg_dis <= 0.01))) {
			data[point_count - 1] = trail_pos;
			//say(optimised);
		}
		else {
			data[point_count] = trail_pos;

			if (point_count < 5 * grid_sz - 1) {
				// after point_count = trail_size*sz - 1 we keep 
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


	void delete_buffer() {
		vbos[state].delete_buffer();
	}

	void draw() {

		//for (int i = 0; i < point_count; i++) std::cout << vbos[state].data[i].x << "  ";
		glBindVertexArray(vao);

		//dbg(point_count);

		if (point_count < 2) return;

		

		glDrawArraysInstanced(
			GL_TRIANGLE_STRIP,
			0,
			4,              // 4 vertices per instance: a quad per trail segment
			point_count - 1); // one instance per segment, not per point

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
		G = glm::vec3(0.f);
		velocity = glm::vec3(0.f);
		snd_moment = 0;
		moment = glm::vec3(0.f);
		time_ = 0;
		last_render_update = glm::vec3(0.f);

	}

	bool at_minima() {
		return len() >= prev_pos_len && avg_acc_m <= 10e-4 && avg_dis < 0.1;
	}

	glm::vec3 update_directn() {

		time_++;
		currnt_cell = cell_prespective_rndm_field(trail_pos);
		glm::vec3 gradeint = currnt_cell.gradient();

		if (stopped && !shot) dbg_iter(gradeint, 3);

		float dot = glm::dot(gradeint, gradeint);



		if (type == OptimizerType::AdaGrad) {

			for (int i = 0; i < 3; i++) {
				G[i] += gradeint[i] * gradeint[i];
			}

		}

		if (stopped && !shot) dbg_iter(G, 3);
		if (type == OptimizerType::Rms ||
			type == OptimizerType::Adam) {

			for (int i = 0; i < 3; i++) {
				velocity[i] =
					velocity[i] * params.beta1 +
					(1 - params.beta1) * gradeint[i] * gradeint[i];
			}

		}

		if (type == OptimizerType::Adam) {
			moment = params.beta1 * moment + (1 - params.beta1) * gradeint;

		}
		else {
			moment = params.beta1 * moment + gradeint;
		}

		glm::vec3 update;

		switch (type)
		{

		case OptimizerType::Plain:
			update = params.eta * gradeint;
			break;

		case OptimizerType::AdaGrad:

			for (int i = 0; i < 3; i++) {
				update[i] =
					params.eta * gradeint[i] / (sqrt(G[i]) + params.epsilon());
			}
			break;

		case OptimizerType::Rms:
			for (int i = 0; i < 3; i++) {
				update[i] =
					params.eta * gradeint[i] / (sqrt(velocity[i]) + params.epsilon());
			}
			break;
		case OptimizerType::Adam:
			for (int i = 0; i < 3; i++) {

				float m = moment[i] / (1 - pow(params.beta1, time_));
				float v = velocity[i] / (1 - pow(params.beta2, time_));

				update[i] = params.eta * (m) / (sqrt(v + params.epsilon()));

			}
			break;

		case OptimizerType::Momentum:
			update = params.eta * moment;
		default:
			break;
		}


		return update;
	}


	void update() {

		glm::vec3 update = update_directn();

		glm::vec3 new_pos = trail_pos - update;


		if (stopped && !shot) {

			dbg_iter(new_pos - trail_pos, 3);
			dbg_iter(trail_pos, 3);
			dbg_iter(update, 3);
			dbg_iter(moment, 3);
			dbg_iter(velocity, 3);
			float moment_mag = glm::length(moment);
			dbg(avg_dis, moment_mag);
			std::cout << "\n";
		}



		if (is_at_surface(new_pos)) {
			glm::vec3 old_pos = trail_pos;
			trail_pos = new_pos;
			CellPerspective new_cell = cell_prespective_rndm_field(trail_pos);
			glm::vec3 normal = new_cell.normal();
			trail_pos -= glm::proj(new_cell.relative, normal);

			glm::vec3 unit_gradient = glm::normalize(update);
			glm::vec3 unit_update = glm::normalize(old_pos - trail_pos);

			send_position(unit_update);
			update_avg_update(unit_gradient);

		}

	}
};
