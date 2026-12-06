#ifndef __OPEN_GL_4_SHADER_UNIFORMS__
#define __OPEN_GL_4_SHADER_UNIFORMS__

class ColorRgb;
class Matrix4x4d;
class Vector3Dd;
class Vector4Dd;

/**
Setters of the uniform variables of the shader programs of the GL4
renderers. A uniform that the program does not have (because the compiler
removed it, or the shader does not declare it) is ignored.
*/
class OpenGL4ShaderUniforms {
private:
    OpenGL4ShaderUniforms();

public:
    static void setMatrix(unsigned int programId, const char* name,
                          const Matrix4x4d& matrix);
    static void setVector3(unsigned int programId, const char* name,
                           const Vector3Dd& value);
    static void setVector3(unsigned int programId, const char* name,
                           const ColorRgb& value);
    static void setVector4(unsigned int programId, const char* name,
                           const Vector4Dd& value);
    static void setInt(unsigned int programId, const char* name, int value);
    static void setFloat(unsigned int programId, const char* name,
                         float value);
};

#endif
