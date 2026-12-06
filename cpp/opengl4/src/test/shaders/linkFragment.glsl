#version 410 core
in vec4 incompatible;
out vec4 color;
void main() { color = incompatible; }
