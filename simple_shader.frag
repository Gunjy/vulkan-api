#version 450

layout(location = 0) in vec3 points_colours;
layout(location = 0) out vec4 points_colours_out;

void main()
{
	points_colours_out = vec4(points_colours, 1.0);
}
