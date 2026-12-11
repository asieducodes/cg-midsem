#version 330 core
// Fragment shader: flat colour per sphere (no lighting, as required).
out vec4 FragColor;

uniform vec3 uColor;

void main()
{
    FragColor = vec4(uColor, 1.0);
}
