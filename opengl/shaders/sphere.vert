#version 330 core
// Vertex shader: transforms each sphere-mesh vertex from model space to clip space.
layout (location = 0) in vec3 aPos;

uniform mat4 uModel;       // per-sphere: translate(centre) * scale(radius)
uniform mat4 uView;        // camera
uniform mat4 uProjection;  // perspective

void main()
{
    gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);
}
