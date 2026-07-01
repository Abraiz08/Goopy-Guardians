#version 330 core
out vec4 fragColor;

uniform sampler2D atlasTex;

in vec2 v_uv;

void main()
{
    fragColor = texture(atlasTex, v_uv);
}