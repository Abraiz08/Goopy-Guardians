#version 330 core

uniform sampler2D atlasTex;

in float v_bakeStrength;
in vec4 tint;

in vec2 uvAlbedo;
in vec2 uvNormal;
in vec2 uvHeight;

layout(location = 0) out vec4 albedo;
layout(location = 1) out vec3 normal;
layout(location = 2) out float height;
layout(location = 3) out float bakeStrength;

void main()
{
    vec4 rawAlbedo = texture(atlasTex, uvAlbedo);

    // discard fully transparent fragments
    if (rawAlbedo.a == 0.0)
    discard;
    albedo = vec4(mix(rawAlbedo.rgb, tint.rgb, tint.w), 1.0);

    normal = texture(atlasTex, uvNormal).rgb;
    height = texture(atlasTex, uvHeight).r;
    bakeStrength = v_bakeStrength;
}