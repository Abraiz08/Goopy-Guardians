#version 330 core
// Per-vertex
layout (location = 0) in vec2 inPos;
layout (location = 1) in float inLifetime;
layout (location = 2) in float inMaxLifetime;
layout (location = 3) in float inScale;

out vec2 pos;
out float lifetime;
out float maxLifetime;
out float scale;
out float idx;

uniform int numElems;

void main() {
  pos = inPos;
  lifetime = inLifetime;
  maxLifetime = inMaxLifetime;
  scale = inScale;
  idx = float(gl_VertexID);

  gl_Position = vec4(float(gl_VertexID+1)*2.f/float(numElems) -1.f, 0.f, 0.f, 1.f);
}
