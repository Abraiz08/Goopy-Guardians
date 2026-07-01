#version 330 core
// Per-vertex
layout (location = 0) in vec2 inPos;

// uniforms
uniform mat4 transform;
uniform mat4 projection;
uniform vec4 inColor;

out vec4 color;

void main() {
  gl_Position = projection * transform * vec4(inPos.x, inPos.y, 0.f, 1.f);

  color = inColor;
}
