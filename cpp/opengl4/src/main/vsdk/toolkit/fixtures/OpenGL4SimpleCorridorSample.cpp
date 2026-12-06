#include <cmath>
#include <cstdio>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/fixtures/OpenGL4SimpleCorridorSample.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#include <glad/gl.h>
#include <GL/gl.h>
#endif
OpenGL4SimpleCorridorSample::OpenGL4SimpleCorridorSample()
    : corridor(), initialized(false), shaderProgramId(0), vertexArrayId(0),
      positionBufferId(0), colorBufferId(0),
      modelViewProjectionLocalLoc(-1), withTextureLoc(-1),
      withVertexColorsLoc(-1), diffuseColorLoc(-1), vertexCount(0) {
}

OpenGL4SimpleCorridorSample::~OpenGL4SimpleCorridorSample() {
    if (initialized) {
        dispose();
    }
}

java::String OpenGL4SimpleCorridorSample::readShaderFile(const java::String& filename) {
    FILE* file = fopen(filename.c_str(), "r");
    if (file) {
        fseek(file, 0, SEEK_END);
        long fileSize = ftell(file);
        if (fileSize > 0) {
            fseek(file, 0, SEEK_SET);
            char* buffer = new char[fileSize + 1];
            size_t readSize = fread(buffer, 1, fileSize, file);
            buffer[readSize] = '\0';
            fclose(file);
            java::String result(buffer);
            delete[] buffer;
            return result;
        }
        fclose(file);
    }

    const char* prefixes[] = { "../", "../../", "../../../", "../../../../", nullptr };
    for (int i = 0; prefixes[i] != nullptr; i++) {
        java::String altPath = java::String(prefixes[i]).concat(filename);
        file = fopen(altPath.c_str(), "r");
        if (file) {
            fseek(file, 0, SEEK_END);
            long fileSize = ftell(file);
            if (fileSize > 0) {
                fseek(file, 0, SEEK_SET);
                char* buffer = new char[fileSize + 1];
                size_t readSize = fread(buffer, 1, fileSize, file);
                buffer[readSize] = '\0';
                fclose(file);
                java::String result(buffer);
                delete[] buffer;
                return result;
            }
            fclose(file);
        }
    }

    fprintf(stderr, "Error: Could not open shader file: %s\n", filename.c_str());
    return "";
}

unsigned int OpenGL4SimpleCorridorSample::compileShader(const java::String& source, int type) {
    unsigned int shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        fprintf(stderr, "Shader compilation failed: %s\n", infoLog);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

unsigned int OpenGL4SimpleCorridorSample::compileShaders() {
    java::String vertexSource = readShaderFile("../etc/glslShaders/constantVertexShader.glsl");
    java::String fragmentSource = readShaderFile("../etc/glslShaders/constantPixelShader.glsl");

    if (vertexSource.isEmpty() || fragmentSource.isEmpty()) {
        fprintf(stderr, "Error: Shader files not found\n");
        return 0;
    }

    unsigned int vertexShader = compileShader(vertexSource, GL_VERTEX_SHADER);
    unsigned int fragmentShader = compileShader(fragmentSource, GL_FRAGMENT_SHADER);

    if (vertexShader == 0 || fragmentShader == 0) {
        if (vertexShader != 0) glDeleteShader(vertexShader);
        if (fragmentShader != 0) glDeleteShader(fragmentShader);
        return 0;
    }

    unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success;
    char infoLog[512];
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        fprintf(stderr, "Shader program linking failed: %s\n", infoLog);
        glDeleteProgram(program);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

void OpenGL4SimpleCorridorSample::initialize() {
    java::ArrayList<float> positions;
    java::ArrayList<float> colors;

    buildGeometry(positions, colors);

    shaderProgramId = compileShaders();
    if (shaderProgramId == 0) {
        fprintf(stderr, "Error: Failed to compile shader program\n");
        return;
    }

    modelViewProjectionLocalLoc = glGetUniformLocation(shaderProgramId, "modelViewProjectionLocal");
    withTextureLoc = glGetUniformLocation(shaderProgramId, "withTexture");
    withVertexColorsLoc = glGetUniformLocation(shaderProgramId, "withVertexColors");
    diffuseColorLoc = glGetUniformLocation(shaderProgramId, "diffuseColor");

    unsigned int tmp;

    glGenVertexArrays(1, &vertexArrayId);
    glBindVertexArray(vertexArrayId);

    glGenBuffers(1, &positionBufferId);
    glBindBuffer(GL_ARRAY_BUFFER, positionBufferId);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(float), ArrayListStorage::data(positions), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    glGenBuffers(1, &colorBufferId);
    glBindBuffer(GL_ARRAY_BUFFER, colorBufferId);
    glBufferData(GL_ARRAY_BUFFER, colors.size() * sizeof(float), ArrayListStorage::data(colors), GL_STATIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    vertexCount = positions.size() / 3;
    initialized = true;
}

void OpenGL4SimpleCorridorSample::drawGL(const float* mvpColumnMajor16, const Matrix4x4d& modelViewProjection) {
    if (!initialized) {
        initialize();
    }

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glUseProgram(shaderProgramId);
    glUniformMatrix4fv(modelViewProjectionLocalLoc, 1, GL_FALSE, mvpColumnMajor16);

    if (withTextureLoc >= 0) {
        glUniform1i(withTextureLoc, 0);
    }
    if (withVertexColorsLoc >= 0) {
        glUniform1i(withVertexColorsLoc, 1);
    }
    if (diffuseColorLoc >= 0) {
        glUniform3f(diffuseColorLoc, 1.0f, 1.0f, 1.0f);
    }

    glBindVertexArray(vertexArrayId);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
    glUseProgram(0);
}

void OpenGL4SimpleCorridorSample::dispose() {
    if (positionBufferId != 0) {
        glDeleteBuffers(1, &positionBufferId);
        positionBufferId = 0;
    }
    if (colorBufferId != 0) {
        glDeleteBuffers(1, &colorBufferId);
        colorBufferId = 0;
    }
    if (vertexArrayId != 0) {
        glDeleteVertexArrays(1, &vertexArrayId);
        vertexArrayId = 0;
    }
    if (shaderProgramId != 0) {
        glDeleteProgram(shaderProgramId);
        shaderProgramId = 0;
    }
    initialized = false;
    vertexCount = 0;
}

/**
Fills the positions and the RGB colors of the triangles of the corridor
(see `SimpleCorridorSample::paint`).
*/
void OpenGL4SimpleCorridorSample::buildGeometry(java::ArrayList<float>& positions, java::ArrayList<float>& colors) {
    Gizmo3DDrawList list;

    corridor.paint(&list);
    for (long i = 0; i < list.getPrimitives().size(); i++) {
        const Gizmo3DDrawList::Primitive& p = list.getPrimitives().get(i);
        positions.addAll(p.buildPositions());
        colors.addAll(p.buildRgbColors());
    }
}
