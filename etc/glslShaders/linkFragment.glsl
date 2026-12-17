#version 410 core
// Declared but never defined: compiles, yet every driver must fail to link.
vec4 undefinedColor();
out vec4 color;
void main() { color = undefinedColor(); }
