#version 460 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Color;

out vec3 v_Color;

layout(location = 0) uniform mat4 u_Transform; // projection * view * model

void main()
{
	v_Color = a_Color;
	gl_Position = u_Transform * vec4(a_Position, 1.0);
}
