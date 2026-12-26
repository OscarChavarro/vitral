#version 450

// What is around the tube face, drawn before `crtCompose.frag`: an image as it
// is, over all the window

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D surroundImage;

void main()
{
    outColor = vec4(texture(surroundImage, inUV).rgb, 1.0);
}
