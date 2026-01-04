#version 330 core
layout (location = 0) in vec3 positionIn;
layout (location = 1) in vec2 uvIn;

out vec2 uvOut;

// Uniform transformations. Since we are working with 2D textures, the transformations will also be 2D
// uniform float scaling_factor_y;	// scale_x can be determined using aspect_ratio: x = scale_y * aspect_ratio
// uniform vec2 translation;
// uniform float aspect_ratio;

uniform mat4 transformation_matrix;

void main() {
	uvOut = uvIn;
	vec4 transformedPos = transformation_matrix * vec4(positionIn, 1.0f);
	gl_Position = transformedPos;
}
