# Shader programming guidelines

The shaders of Vitral are optional: a program can use them through the renderers
of the toolkit, use its own, or mix both. This document gives the names that the
renderers expect, so that a shader that follows them works with any of them.

| Folder | Language | Ports | More |
|---|---|---|---|
| [`etc/glslShaders`](../etc/glslShaders) | GLSL for OpenGL 4.1 and, adapted when they are loaded, for WebGL 2 | Java, C++ and TypeScript, which share the files | Inclusion of modules and choice of the indirect illumination: [agents/commonMaterialPlan.md](agents/commonMaterialPlan.md) |
| [`etc/vulkanShaders`](../etc/vulkanShaders) | GLSL for Vulkan 1.4 | C++ | Their own conventions: [vulkan.md](vulkan.md) |

The Turbo C++ port uses the fixed pipeline of OpenGL 1 and has no shaders.

The program `ShadersExample` shows the shaders over an object, a camera and a
light that can be moved. It is the first one to study, in
[Java](../java/testsuite/Jogl4Examples/ShadersExample),
[C++](../cpp/testsuite/OpenGL4Examples/ShadersExample) and
[TypeScript](../typescript/testsuite/VitralWebTestsuiteContainer/src/WebGLExamples/ShadersExample).

## Names of the variables

A name is a concept followed by its coordinate context: the normal in world
coordinates is `NGlobal`.

| Context | Meaning |
|---|---|
| `Global` | World coordinates |
| `Object` | Coordinates of the vertex data |
| `Local` | From the coordinates of the object to those of its use, in the names of matrices |
| `View` | Coordinates relative to the camera |

The concepts have the letters of [FOLE1992]:

| Concept | Meaning |
|---|---|
| `P` | Position of a point |
| `N` | Normal, usually of length one |
| `L` | Direction from the point to a light source |
| `V` | Direction from the point to the eye |
| `H` | Halfway vector, the direction of maximum highlight, [FOLE1992] 16.1.4 |
| `Ka`, `Kd`, `Ks` | Ambient, diffuse and specular coefficients |

Everything else has a whole name: `cameraPositionGlobal`, `phongExponent`.

## Parameters of the shaders of `etc/glslShaders`

A renderer sets a uniform only when the program has it, so a shader declares
only those that it reads.

### Vertex attributes

```glsl
layout(location = 0) in vec4 PObject;
layout(location = 1) in vec3 NObject;
layout(location = 2) in vec2 uvVertexTextureCoordinate;
layout(location = 3) in vec3 TObject; // Tangent, for bump mapping
layout(location = 4) in vec3 BObject; // Binormal, for bump mapping
```

A shader without illumination may read a color in location 1 instead of the
normal.

### Matrices and camera

```glsl
uniform mat4 modelViewProjectionLocal;
uniform mat4 modelViewLocal;
uniform mat4 modelViewITLocal; // Inverse transpose, for the normals
uniform vec3 cameraPositionGlobal;
```

### Lights

In [`illumination/sceneLights.glsl`](../etc/glslShaders/illumination/sceneLights.glsl):

```glsl
uniform vec3 lightPositionsGlobal[8];
uniform vec3 lightColorsGlobal[8];
uniform int numberOfLights;
uniform vec3 ambientLightsEmission; // Sum of the ambient lights, which are not in the arrays
```

### Material

```glsl
uniform vec3 ambientColor;
uniform vec3 diffuseColor;
uniform vec3 specularColor;
uniform float phongExponent;

// Cook-Torrance only
uniform vec3 cookF0;
uniform float cookRoughness, cookKs, cookKd, cookAlpha;
```

### Maps

```glsl
uniform sampler2D sTexture;
uniform sampler2D sNormalMap;
uniform int withTexture;
uniform vec3 bumpScale;
```

## Names of the files

A program is a vertex file and a pixel file, named after what the
`RendererConfiguration` asks for:

| Vertex | Pixel |
|---|---|
| `phongTextureVertexShader.glsl` | `phongTexturePixelShader.glsl` |
| `phongTextureBumpVertexShader.glsl` | `phongTextureBumpPixelShader.glsl` |

## References

- [FOLE1992] Foley, van Dam, Feiner, Hughes. Computer Graphics: Principles and
  Practice, second edition. Addison Wesley, 1992.
