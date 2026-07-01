#version 330 core
out vec4 fragColor;

uniform sampler2D atlasTex;

in vec2 v_uv;
in vec4 tint;
in float opacity;

void main()
{
    vec4 texColor = texture(atlasTex, v_uv);

    // apply tint based on strength stored in tint.w
    vec3 mixedColor = mix(texColor.rgb, tint.rgb, tint.w);
    fragColor = vec4(mixedColor, texColor.a * opacity);
}