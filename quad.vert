#version 450
// Um canto de um retângulo: a posição já em espaço de recorte (a CPU converte de pixels), a cor e a textura.
layout(location = 0) in vec3 a_position;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec2 a_uv;
layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_color;

void main()
{
	gl_Position = vec4(a_position, 1.0);
	v_uv = a_uv;
	v_color = a_color;
}
