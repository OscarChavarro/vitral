#version 450

// Fullscreen triangle generated from gl_VertexIndex (no vertex buffer), as
// VulkanFullscreenPass expects. Same as the WhittedRaytracer passthrough.vert:
// uv (0, 0) is the top left corner of the viewport.

layout(location = 0) out vec2 outUV;

void main()
{
    outUV = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(outUV * 2.0 - 1.0, 1.0, 1.0);
}
