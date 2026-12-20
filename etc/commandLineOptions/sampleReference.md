Usage: `sample [options] SCENE`

Renders SCENE with the selected method. A sample of every kind of option, for the tests of the command line framework.

### Help options

- `-h, --help`: Print this help and exit.
- `--print-configuration`: Print the value of every option, as a command line that gives the same configuration, and exit.

### General options

- `--method METHOD`: Rendering method. Default: ray-casting.
  - `ray-casting`: One ray per pixel, no shadows
  - `path-tracing`: Monte Carlo path tracing
  - `gauss-seidel`: Radiosity solved by Gauss-Seidel iterations
- `--width N`: Width of the output image, in pixels. Default: 640.
  - Range: 1 to 65536.
- `--seed N`: Seed of the random numbers. Default: 12345.
- `--gamma GAMMA`: Gamma of the display. Default: 1.7.
  - Range: 0.1 to 10.0.
- `-o, --output FILE`: Image file to write.
- `--title-text TEXT`: Text written in the image corner. Default: rendered with VITRAL.
- `--verbose`: Write more messages on standard error.
- `--[no-]backface-culling`: Skip the faces that look away from the camera. Default: on.
- `--with FEATURE,...`: Features to turn on, separated by commas.
  - `lights`: Light sources
  - `shadows`: Shadows
  - `textures`: Textures
- `--overlay FILE`: Image to draw over the result.
  - Can be given several times.
- `--camera-position X Y Z`: Position of the camera. Default: 10.0 0.0 0.0.
- `--white-point X Y`: CIE xy chromaticity of the white. Default: 0.3333 0.3333.
- `--background-color R G B`: Color of the background. Default: 0.0 0.0 0.0.
  - Range of each value: 0.0 to 1.0.

### Path tracing options

Only with `--method path-tracing`.

- `--path-tracing-samples-per-pixel N`: Paths traced through each pixel. Default: 16.
  - Range: 1 to 1000000.
- `--[no-]path-tracing-russian-roulette`: End paths at random, unbiased. Default: off.

### Window system options

- `-display NAME`: X display to connect to.
- `-iconic`: Start minimized.
