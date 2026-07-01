#version 330 core
uniform vec2 textureDimensions;

// In same units as quadDimensions, NOT output dimensions
uniform vec2 sampleDimensions;
uniform vec2 sampleBottomLeft;

// in screen space
uniform vec2 quadPosition;
uniform vec2 quadDimensions;

layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inUv;

out vec2 v_uv;


void main() {

    v_uv = (inUv * sampleDimensions / textureDimensions) + (sampleBottomLeft / textureDimensions);

    vec2 pixelPos = quadPosition + inPos.xy * quadDimensions;
    vec2 ndc      = 2.0 * pixelPos / sampleDimensions - 1.0;

    gl_Position = vec4(ndc, inPos.z, 1.0);
}