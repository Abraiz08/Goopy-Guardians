#version 330 core
uniform vec2 G_BUFFER_MAX_DIMENSIONS;

uniform vec2 cameraPosition;
uniform vec2 cameraDimensions;

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inUv;


out vec2 v_positionWorld;
out vec2 v_uv;

out vec2 v_pos;

void main() {
    v_positionWorld.x = (inPos.x * cameraDimensions.x) + cameraPosition.x;
    
    // World Y is down, NDC Y is up :(
    v_positionWorld.y = (-inPos.y * cameraDimensions.y) + cameraPosition.y;

    v_uv = inUv * cameraDimensions / G_BUFFER_MAX_DIMENSIONS;

    v_pos = inPos.xy * 2.0;

    gl_Position = vec4(inPos.xy * 2.0, inPos.z, 1.0);
}