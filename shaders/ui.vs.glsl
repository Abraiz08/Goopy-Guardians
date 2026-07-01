#version 330 core

uniform vec2 atlasDimensionsPx;                    // texture W,H in pixels
uniform mat4 projectionMat;

// Per-vertex
layout (location = 0) in vec3 inPos;
layout (location = 1) in vec2 inUv;

// Per-instance
layout (location = 5) in vec3 translation; 
layout (location = 6) in float rotation;
layout (location = 7) in vec2 scale;
layout (location = 8) in float inOpacity;
layout (location = 9) in vec4 inTint;       // rgba
layout (location = 10) in vec4 inAtlasRectPx; // x,y,w,h in pixels for rects


out float opacity;
out vec4 tint;

out vec2 v_uv;

mat4 makeModelMatrix(vec3 translation,
                     float rotation,
                     vec2 scale, 
                     vec2 dimensions)    
{
    vec2 s = dimensions * scale;

    // rotation around Z
    float c = cos(rotation);
    float sines = sin(rotation);

    mat4 modelMat = mat4(1.0);

    // Column 0: rotated + scaled X axis
    modelMat[0] = vec4( c * s.x, sines * s.x, 0.0, 0.0);
    // Column 1: rotated + scaled Y axis
    modelMat[1] = vec4(-sines * s.y, c * s.y, 0.0, 0.0);
    // Column 2: unused z info
    modelMat[2] = vec4(0.0, 0.0, 1.0, 0.0);
    // Column 3: translation
    modelMat[3] = vec4(translation, 1.0);

    return modelMat;
}

void main() {

    mat4 modelMat = makeModelMatrix(translation, rotation, scale, inAtlasRectPx.zw);

    gl_Position = projectionMat * modelMat * vec4(inPos.x, inPos.y, inPos.z, 1.0);

    opacity = inOpacity;
    tint = inTint;

    // atlas UVs
    vec2 uvAtlasPx = inUv * inAtlasRectPx.zw + inAtlasRectPx.xy;

    v_uv  = uvAtlasPx / atlasDimensionsPx;
}

