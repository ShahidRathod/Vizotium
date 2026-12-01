#include "pch.h"
#include "OpenGLSetup.h"
#include "Gaussian.h"
#include <utility>


# define DEBUG_VAR(x) std::cout << ##x <<" " <<x<<"\n"

//DECLARE_CONSTEXPR_GRID_SZ;

constexpr int grid_sz_sq = grid_sz * grid_sz;

constexpr int offsetInstanceDivisor = grid_sz_sq;
constexpr int map_instance_count = 2 * grid_sz_sq;

constexpr int offset_layout = 0;
constexpr int height_layout = 1;
constexpr int heightclr_layout = 2;
constexpr int noise_layout = 3;
constexpr int noiseclr_layout = 4;
constexpr int noise_layout_stride = sizeof(float) * grid_sz_sq;
void update_MVP_n_send(GLuint loc);

ComplexNoise<grid_pow> noise;

VBO<3, glm::vec3> offset;

constexpr float screee_dis = 0.1;

constexpr float map_margin_px = 20.0f;
constexpr float map_gap_px = 10.0f;

glm::vec3 offset_data[] = {
    { 0.0f, 0.0f, 0.0f }, // top map, placed by update_map_offsets()
    { 0.0f, 0.0f, 0.0f }, // bottom map, placed by update_map_offsets()
    { 1, 0.0f, 0.0f },
};

glm::vec3* surface_offset = &offset_data[2];
glm::vec3* offset_ptr;
glm::vec2 mapscale = { 0.5f * map_scale, 0.5f * map_scale };
bool win_resized = true;
bool map_offsets_ready = false;

void update_map_offsets() {
    float left_margin = 2.0f * map_margin_px / winwidth;
    float bottom_margin = 2.0f * map_margin_px / winheight;
    float gap = 2.0f * map_gap_px / winheight;

    float map_w = mapscale.x;
    float map_h = mapscale.y;

    float x = -1.0f + left_margin + map_w * 0.5f;
    float bottom_y = -1.0f + bottom_margin + map_h * 0.5f;
    float top_y = bottom_y + map_h + gap;

    offset_data[0] = { x, top_y, 0.0f };
    offset_data[1] = { x, bottom_y, 0.0f };

    if (map_offsets_ready) {
        memcpy(offset.data, offset_data, sizeof(offset_data));
        offset.bind();
        offset.upload(GL_STATIC_DRAW);
    }
}

SurfaceEBO<grid_sz> sur_ebo;
// random fields


PersistantPlainVBO<grid_sz_sq * 2> rndm_field;
float* rndm_field_persitant;

// first half contains the rndm_field
//second half contains the noise


GLsync draw_done;

//ShaderReader<4000, 64> reader("shaders.h");

GLuint surface_program = 0;

GLuint grid_szLoc;
GLuint mvpLoc;
GLuint mapscaleLoc;
GLuint vaos[4];


void update_rndm_field() {

    noise.make_new_field();
    noise.output_grayscale(rndm_field.data);
    noise.grayscale_noise(rndm_field.data + grid_sz_sq);

    //field_debug
    //memset(rndm_field.data, 0.5, grid_sz_sq * sizeof(float));
    
    /*for (int i = 0; i < grid_sz; i++) {
        for (int j = 0; j < grid_sz; j++) {
            float l = (float)(i) / (grid_sz);
            rndm_field.data[i * grid_sz + j] = l;
        }
    }*/
    
    GLenum type = glClientWaitSync(draw_done, 0, (int)1e4);

    switch (type)
    {
    case GL_ALREADY_SIGNALED:
        std::cout << "already signaled";
    case GL_CONDITION_SATISFIED:
        std::cout << "condition satisfied";
    case GL_TIMEOUT_EXPIRED:
        std::cout << "time out ";
    case GL_WAIT_FAILED:
        std::cout << "error in sync";
    default:
        break;
    }
    rndm_field.flushfull();
}

void setup_surface(GLuint program) {

    update_map_offsets();
    memcpy(offset.data, &offset_data, sizeof(offset_data));

    glerror(" e1");
    grid_szLoc = glGetUniformLocation(program, "grid_sz");
    mvpLoc = glGetUniformLocation(program, "MVP");
    mapscaleLoc = glGetUniformLocation(program, "mapscale");
    glerror(" e2");
    
    GLuint& vao = vaos[0];
    GLuint& mapscalevao = vaos[1];
    GLuint& mapoffsetvao = vaos[2];
    GLuint& sur_vao = vaos[3];

    glerror(" e3");

    glGenVertexArrays(4, vaos);
    glBindVertexArray(vao);
    glerror(" e4");

    //this only generated buffer ids

    rndm_field.init_buffer();
    offset.init_buffer();
    sur_ebo.init_buffer();


    rndm_field.map_persistant();
    rndm_field.map_coherent();
    rndm_field.map_write();

   

    glerror(" e5");

    rndm_field.bind();
    rndm_field.upload_persistant();
    rndm_field.map_full();

    update_rndm_field();

    glerror(" e8");

    sur_ebo.bind();
    sur_ebo.upload(GL_DYNAMIC_DRAW);

    glVertexAttribPointer(
        height_layout,
        1,
        GL_FLOAT,
        GL_TRUE,
        sizeof(float),
        nullptr
    );

    glerror(" e9");

    glEnableVertexAttribArray(height_layout);
    glVertexAttribPointer(
        heightclr_layout,
        1,
        GL_FLOAT,
        GL_FALSE,
        sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(heightclr_layout);

    glerror(" e10");

    glVertexAttribPointer(
        noise_layout,
        1,
        GL_FLOAT,
        GL_TRUE,
        sizeof(float),
        (void*)(noise_layout_stride)
    );

    glEnableVertexAttribArray(noise_layout);
    glerror(" e11");


    glVertexAttribPointer(
        noiseclr_layout,
        1,
        GL_FLOAT,
        GL_FALSE,
        sizeof(float),
        (void*)noise_layout_stride
    );

    glEnableVertexAttribArray(noiseclr_layout);

    glerror(" e12");

    offset.bind();
    offset.upload(GL_STATIC_DRAW);
    map_offsets_ready = true;
    glVertexAttribPointer(
        offset_layout,
        3,
        GL_FLOAT,
        GL_TRUE,
        3 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(offset_layout);
    glVertexAttribDivisor(offset_layout, 1); // first the ortho progrction will be drawn

    glerror(" e13");

    glUseProgram(program);
    glUniform1i(grid_szLoc, grid_sz);
    //glUniform2fv(mapscaleLoc, 2, &mapscale[0]);

    glerror(" e14");

}

GLuint surface_setup() {

    surface_program = glCreateProgram();

    reader->compile_shader_for("surface", GL_VERTEX_SHADER, surface_program);
    reader->compile_shader_for("surface", GL_FRAGMENT_SHADER, surface_program);

    linkprogram(surface_program);

    glerror("before surface_setup");
    setup_surface(surface_program);
    glerror("after surface_setup");

    return surface_program;
}


void draw_field(bool inp) {
    glUseProgram(surface_program);
    glBindVertexArray(vaos[0]);

    if (win_resized) {
        glUniform2fv(mapscaleLoc, 1, &mapscale[0]);
        win_resized = false;
    }

    if (inp) update_MVP_n_send(mvpLoc);


    glPolygonOffset(5.0f, 5.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glDrawElementsInstanced(
        GL_TRIANGLE_STRIP,
        sur_ebo.draw_count(),
        GL_UNSIGNED_SHORT,
        nullptr,
        3);

    draw_done = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
}

GLuint grid_program;
GLuint grid_shader_grid_szLoc;
GLuint grid_mvpLoc;
GLuint nolinesLoc;


int nolines = grid_sz / 3;

void grid_setup() {

    grid_program = glCreateProgram();


    reader->compile_shader_for("line", GL_VERTEX_SHADER, grid_program);
    reader->compile_shader_for("line", GL_FRAGMENT_SHADER, grid_program);

    linkprogram(grid_program);

    grid_shader_grid_szLoc = glGetUniformLocation(grid_program, "grid_sz");
    grid_mvpLoc = glGetUniformLocation(grid_program, "MVP");
    nolinesLoc = glGetUniformLocation(grid_program, "nolines");

    glUseProgram(grid_program);

    glUniform1i(grid_shader_grid_szLoc, grid_sz);
    glUniform1i(nolinesLoc, nolines);

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, rndm_field.id);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, rndm_field.id);

}


void draw_grid(bool inp) {

    glUseProgram(grid_program);

    if (inp) {
        update_MVP_n_send(grid_mvpLoc);
    }
    
    glDrawArraysInstanced(
        GL_TRIANGLE_STRIP,
        0,
        2 * (grid_sz-1),
        2 * nolines);

}



CellPerspective cell_prespective_rndm_field(glm::vec3 pos) {
    //dbg(rndm_field.data);
    return CellPerspective{ pos,rndm_field.data };
}


bool camera_close_surface(glm::vec3& cam_pos) {

    glm::vec3 pos = cam_pos;
    pos.y -= 0.05f;


    constexpr float skin = 0.0001f;

    if (!is_at_surface(cam_pos))
        return 0;


    // if we are below surface then the distance will be negetive 

    CellPerspective cell = cell_prespective_rndm_field(pos);
    glm::vec3 normal = cell.normal();

    float distance = glm::dot(cell.relative, normal);
    distance -= skin;

    if (distance < 0.0f) cam_pos -= normal * distance;
    return 0;

}

bool cursr_on_surface(glm::vec3 cam_pos, glm::vec3 eye, glm::vec3& point_pos) {

    int i = 0;
    int bound_count = 0;

    int start = 0;
    int end = 1;

    glm::vec3 lines[2] = { glm::vec3(0) ,glm::vec3(0) };

    while (i < 4 && bound_count <= 2) {

        float  side = (i % 2 == 0) ? -0.5 : 0.5;
        float intrcpt;
        int intrcpt_indx, side_indx;

        if (i < 2) {
            intrcpt_indx = 0;
            side_indx = 2;
            intrcpt = (side - cam_pos.z) * (eye.x / eye.z) + cam_pos.x;
        }
        else {

            intrcpt_indx = 2;
            side_indx = 0;
            intrcpt = cam_pos.z - (side + cam_pos.x) * (eye.z / eye.x);
        }

        intrcpt = (float)((int)(intrcpt * grid_sz)) / grid_sz;

        if (bound(intrcpt)) {
            glm::vec3 point(0);
            point[intrcpt_indx] = intrcpt;

            if (i >= 2) side *= -1;

            point[side_indx] = side;


            //y = yp + m1(x - xp) + m2(z-zp) 

            float mx = eye.y / eye.x;
            float mz = eye.y / eye.z;

            bool mx_bound = std::abs(mx) < 15;
            bool mz_bound = std::abs(mz) < 15;

            mx = mx_bound ? mx : 0;
            mz = mz_bound ? mz : 0;

            dbg(mx, mz);

            float height = cam_pos.y
                + (mx * (point.x - cam_pos.x)
                    + mz * (point.z - cam_pos.z))
                / (mx_bound + mz_bound);

            point.y = height;
            lines[bound_count] = point;
            //dbg(side_indx, intrcpt_indx, i);
            bound_count++;
        }
        i++;
    }

    if (bound_count < 2) return false;
    //dbg_iter(lines[start], 3);
    //dbg_iter(lines[end], 3);
    if (glm::length(lines[start] - cam_pos) > 
        glm::length(lines[end] - cam_pos)) {
        std::swap(lines[start], lines[end]);
    }

    glm::vec3 line_strip = lines[start];
    glm::vec3 directn = glm::normalize(lines[end] - lines[start]);

    //dbg_iter(line_strip, 3);
    std::vector<int> x_indx, z_indx;

    int v = 0;
    while (open_is_at_surface(line_strip)) {

        int x = (line_strip.x + 0.5) * grid_sz;
        int z = (line_strip.z + 0.5) * grid_sz;
        x_indx.push_back(x);
        z_indx.push_back(z);

        //dbg(x, z);
        //rndm_field.data[x + z * grid_sz] = line_strip.y;
        //rndm_field.data[z + x * grid_sz] = 0.3;
        float& h = rndm_field.data[x + z * grid_sz];
        
        if (std::abs(h - line_strip.y) < 0.01) {
            CellPerspective cell = cell_prespective_rndm_field(line_strip);
            point_pos = cell.point_on_quad();
            return true;
        }

        line_strip += (directn / (float)grid_sz);

        
        //if (v > grid_sz / 2) { break; }
        v++;
    }

    /*for (int i = 0; i < x_indx.size(); i++) {
        int x = x_indx[i];
        int z = z_indx[i];
        rndm_field.data[x + z * grid_sz] = 0;
    }*/

    return false;


}
void new_optimizer(glm::vec3);

void add_optim_at_cursr(glm::vec3 cam_pos, glm::vec3 eye,bool ui_mode) {
    glm::vec3 point_pos;

    if (!ui_mode &&
        cursr_on_surface(cam_pos, eye, point_pos)) {

        new_optimizer(point_pos);
    }


}