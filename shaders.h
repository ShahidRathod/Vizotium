<heightmap>

<vertex>

#version 440 core

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 offset;
layout(location = 2) in float height;
layout(location = 3) in float height_clr;
layout(location = 4) in float noise;


uniform vec3 scale;
uniform int grid_sz;
out vec3 clr;

<viridis>
vec3 color(float h)
{
    h = clamp(h, 0.0, 1.0);
    const vec3 c0 = vec3(0.2446, 0.0284, 0.3552);
    const vec3 c1 = vec3(1.3097, 1.2498, 1.0515);
    const vec3 c2 = vec3(-8.5613, -0.5851, -1.0321);
    const vec3 c3 = vec3(13.5837, 0.7695, -0.8296);
    const vec3 c4 = vec3(-5.5793, -0.5587, 0.5341);

    return clamp(c0 + h * (c1 + h * (c2 + h * (c3 + h * c4))), 0.0, 1.0);
}

< / viridis>

const vec3 xyoffset = vec3(0, 0, 0);

<xyzcoords>

vec3 xyzcoords(int i, float h) {
    i = i % (grid_sz * grid_sz);
    int x_i = (i % grid_sz);
    int y_i = (i / grid_sz);

    float x = x_i;
    float y = y_i;

    int is_even = int((x_i + y_i) % 2 != 0);
    return vec3(x / grid_sz - 0.5, h, y / grid_sz - 0.5);
}
< / xyzcoords>



void main()
{
    vec3 mappoint = xyzcoords(gl_InstanceID, 0);

    clr = color(height);
    gl_Position = vec4(scale * (pos + mappoint) + offset, 1.0);

}

< / vertex>




<fragment>
#version 440 core
const float opacity = 1.0;
<color>
in vec3 clr;
out vec4 FragColor;

void main()
{
    FragColor = vec4(clr, opacity);
}
< / color>
< / fragment>


< / heightmap>


<surface>

<vertex>

#version 440 core

layout(location = 0) in vec3 offset;
layout(location = 1) in float height;
layout(location = 2) in float heightclr;
layout(location = 3) in float noise;
layout(location = 4) in float noiseclr;

uniform int grid_sz;
uniform vec2 mapscale;
uniform mat4 MVP;

out vec3 clr;


<$viridis>

<$xyzcoords>

vec3 contour(vec3 c)
{
    float fac = 100.0;
    float interval = 10.0;
    float k = fac * c.z;

    for (float i = -fac; i < fac; i += interval)
    {
        if (i - 0.5 <= k && k < i + 0.5)
            return vec3(1.0);
    }

    return c;
}


void main() {


    int ins_id = gl_InstanceID;

    float h = height;
    float color_h = (ins_id == 0) ? noise : height;

    vec3 coords = xyzcoords(gl_VertexID, h);

    if (ins_id == 0) color_h = pow(color_h, 0.11f);
    clr = color(color_h);



    if (ins_id == 2)
    {
        //coords.yz = coords.zy;
        gl_Position = MVP * vec4(coords, 1);

    }
    else {

        coords.yz = coords.zy; // this is rotation along x axis
        coords.xy *= mapscale;
        coords.xy += offset.xy;
        coords.z = -1; // map is always closer than 3d surface 

        gl_Position = vec4(coords, 1);
        if (ins_id == 1) clr = contour(clr);

    }

}

< / vertex>

<fragment>
<$heightmap:fragment>
< / fragment>

< / surface>


<line>

<vertex>
#version 440 core

uniform int grid_sz;
uniform mat4 MVP;
uniform int nolines;

layout(location = 3) in float height_clr;

layout(binding = 6, std430) readonly buffer line_buffer {
    float height[];
};

out vec3 clr;


<$xyzcoords>

<$viridis>

int index(int v_id, int ins_id) {
    int line_space = grid_sz / nolines;
    int t = ins_id / (nolines);
    int i = v_id / 2;
    int j = line_space * ins_id;
    int index =
        i * (1 - t) + i * t * grid_sz +
        j * t + j * (1 - t) * grid_sz;

    return index;
}

vec3 line_point(int v_id, int ins_id) {
    int indx = index(v_id, ins_id);
    return xyzcoords(indx, height[indx]);

}


float line_thickness = 0.002;

<perpen_point>
vec4 perpen_point(vec4 pos, vec4 p1_mvp, vec4 p2_mvp) {

    vec4 s_p1_mvp = p1_mvp / p1_mvp.w;
    vec4 s_p2_mvp = p2_mvp / p2_mvp.w;

    vec2 line = s_p2_mvp.xy - s_p1_mvp.xy;

    vec2 line_p = normalize(vec2(-line.y, line.x));

    return vec4(
        pos.xy + line_thickness * line_p * pos.w,
        pos.zw
    );

}
< / perpen_point>


void main() {

    <is_even>
        int v_id = gl_VertexID;
    int ins_id = gl_InstanceID;
    bool is_even = v_id % 2 == 0;
    < / is_even>

        int p1_index = index(v_id, ins_id);
    vec3 p1 = line_point(v_id, ins_id);
    //p1.yz = p1.zy;

    vec4 p1_mvp = MVP * vec4(p1, 1.0);
    vec3 p2 = line_point(v_id + 2, ins_id);

    if (is_even) {
        gl_Position = p1_mvp;
    }
    else {
        vec4 p2_mvp = MVP * vec4(p2, 1.0);
        gl_Position = perpen_point(p1_mvp, p1_mvp, p2_mvp);
    }

    clr = color(height[p1_index]);

}

< / vertex>

<fragment>
#version 440 core


out vec4 FragColor;
in vec3 clr;

void main() {

    float b = 1;
    FragColor = vec4(clr * 0.75, b);
}

< / fragment>
< / line>

<trial>

<vertex>
#version 440 core



layout(location = 1) in vec3 ep1;
layout(location = 2) in vec3 ep2;

uniform mat4 MVP;
out vec3 clr;
int grid_sz = 500;

float line_thickness = 0.001;

<$perpen_point>

void main() {


    <$is_even>;

    vec4 p1_mvp = MVP * vec4(ep1, 1.0);
    vec4 p2_mvp = MVP * vec4(ep2, 1.0);

    vec4 pos;

    if (v_id < 2) {
        pos = p1_mvp;
    }
    else {
        pos = p2_mvp;
    }

    if (is_even) {
        gl_Position = pos;
    }
    else {

        gl_Position = perpen_point(pos, p1_mvp, p2_mvp);
    }

    clr = vec3(1, 1, 1);
}

< / vertex>


<fragment>
#version 440 core
const float opacity = 0.7;
<$heightmap:fragment:color>
< / fragment>

< / trial>


<crosshair>

<vertex>
#version 440 core

uniform vec2 position;
uniform vec2 mapscale;

const vec2 points[] = vec2[](

    vec2(-0.02, -0.002),
    vec2(0.02, -0.002),
    vec2(0.02, 0.002),

    vec2(-0.02, -0.002),
    vec2(0.02, 0.002),
    vec2(-0.02, 0.002),

    // Vertical line
    vec2(-0.002, -0.02),
    vec2(0.002, -0.02),
    vec2(0.002, 0.02),

    vec2(-0.002, -0.02),
    vec2(0.002, 0.02),
    vec2(-0.002, 0.02)
    );

out vec3 clr;

void main()
{
    vec2 ndc = points[gl_VertexID] * mapscale * 1.5;
    gl_Position = vec4(ndc + position, -1.0, 1.0);

    clr = vec3(1, 1, 1);
}

< / vertex>

<fragment>
<$heightmap:fragment>
< / fragment>

< / crosshair>

<debug>

<vertex>
#version 440 core

uniform mat4 MVP;
out vec3 clr;

const vec3 vertices[3] = vec3[3](
    vec3(-0.5, -0.5, 0.0),
    vec3(0.5, -0.5, 0.0),
    vec3(0.0, 0.5, 0.0)
    );


void main() {
    <$is_even>;

    gl_Position = MVP * vec4(vertices[v_id], 1) * mapscale;
    clr = vec3(1, 1, 1);

}

< / vertex>

<fragment>
<$heightmap:fragment>
< / fragment>

< / debug>

<text>

<vertex>

#version 440 core
layout(location = 0) in vec4 vertex; // <vec2 pos, vec2 tex>
out vec2 TexCoords;
uniform mat4 projection;

void main()
{
    gl_Position = projection* vec4(vertex.xy, 0.0, 1.0);
    //gl_Position.z = -1.2;
    TexCoords = vertex.zw;
}

</vertex>


<fragment>

#version 440 core
in vec2 TexCoords;
out vec4 color;


uniform int tex_type;
uniform sampler2D text;
uniform vec3 textColor;

void main() {

    if (tex_type == 0) {

        vec4 sampled = vec4(1.0, 1.0, 1.0, texture(text, TexCoords).r);
        color = vec4(textColor, 1.0) * sampled;
    }

    if (tex_type == 1) {

        vec3 rbg =
            texture(text, TexCoords).rbg;

        color = vec4(rbg, 1.0);
    }

}

</fragment>

</text>

<widget>

<vertex>
#version 440 core

layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 edge;
layout(location = 2) in vec4 color;

uniform mat4 projection;

out vec4 vcolor;

void main()
{
    int vertex_id = gl_VertexID % 6;

    const vec2 corners[6] = vec2[](
        vec2(0, 0),
        vec2(1, 0),
        vec2(0, 1),
        vec2(0, 1),
        vec2(1, 0),
        vec2(1, 1)
        );

    vec2 p = pos + edge * corners[vertex_id];

    gl_Position = projection * vec4(p, 0.0, 1.0);

    gl_Position.z = -gl_Position.w;

    vcolor = color;
}
< / vertex>


<fragment>

#version 440 core
in vec4 vcolor;
out vec4 FragColor;

void main() {

    FragColor = vcolor;
}

</fragment>

< / widget>

