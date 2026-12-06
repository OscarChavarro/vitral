#version 410 core
out vec3 incompatible;
void main() { incompatible = vec3(1); gl_Position = vec4(0, 0, 0, 1); }
