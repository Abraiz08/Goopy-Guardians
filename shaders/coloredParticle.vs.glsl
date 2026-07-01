#version 330 core
// Per-vertex
layout (location = 0) in vec2 inPos;
layout (location = 1) in float inScale;
layout (location = 2) in vec3 inColor;

out vec3 color;

uniform mat4 transform;
uniform mat4 projection;

void main()
{
  gl_Position = projection * transform * vec4(inPos.xy, 0.f, 1.f);
  gl_PointSize = inScale;

  color = inColor;
}
