#version 330 core

in vec2 channelTex;
out vec4 outColor;

uniform sampler2D uTex;

void main()
{
    outColor = texture(uTex, channelTex);
}