#ifndef CAMERA_RAYS_GLSL
#define CAMERA_RAYS_GLSL

#include "common/vectorArithmetic.glsl"
#include "geometry/geometryTables.glsl"

// The primary rays of a perspective camera: CameraRaySampler::
// generateDirection followed by Vector3Dd::normalized(epsilon), with the same
// operations in the same order, so in double precision they are the rays of
// the CPU, bit for bit. (The rays of whitted.glsl are the ones of generateRay,
// which computes them in another way.)
//
// The camera is a block of CAMERA_NUMBERS numbers that VulkanCameraRayPacker
// writes. A program with other data before it defines CAMERA_RAY_NUMBERS, its
// place in numbers[], before including this file.

#ifndef CAMERA_RAY_NUMBERS
#define CAMERA_RAY_NUMBERS 0
#endif

const int CAMERA_EYE = 0;
const int CAMERA_FRONT = 3;
const int CAMERA_RIGHT_WITH_SCALE = 6;
const int CAMERA_UP_WITH_SCALE = 9;
const int CAMERA_DEPTH = 12;  // Length of the scaled front vector
const int CAMERA_VIEWPORT_X_SIZE = 13;
const int CAMERA_VIEWPORT_Y_SIZE = 14;
const int CAMERA_EPSILON = 15; // Tolerance of the normalization of a ray
const int CAMERA_NUMBERS = 16;

rvec3 cameraEye()
{
    return readNumbers3(CAMERA_RAY_NUMBERS + CAMERA_EYE);
}

// CameraRaySampler::generateDirection: the direction through the image point
// (x, y), before its normalization; pixel (0, 0) is the top left one, and a
// pixel spans one unit
rvec3 cameraRawDirection(real x, real y)
{
    real width = numbers[CAMERA_RAY_NUMBERS + CAMERA_VIEWPORT_X_SIZE];
    real height = numbers[CAMERA_RAY_NUMBERS + CAMERA_VIEWPORT_Y_SIZE];
    real depth = numbers[CAMERA_RAY_NUMBERS + CAMERA_DEPTH];
    rvec3 front = readNumbers3(CAMERA_RAY_NUMBERS + CAMERA_FRONT);
    rvec3 right = readNumbers3(CAMERA_RAY_NUMBERS + CAMERA_RIGHT_WITH_SCALE);
    rvec3 up = readNumbers3(CAMERA_RAY_NUMBERS + CAMERA_UP_WITH_SCALE);
    precise real u = (x - width / real(2.0)) / width;
    precise real v = ((height - y) - height / real(2.0)) / height;
    precise rvec3 direction = rvec3(
        (right.x * u + up.x * v) / depth + front.x,
        (right.y * u + up.y * v) / depth + front.y,
        (right.z * u + up.z * v) / depth + front.z);
    return direction;
}

// Unit direction through the image point (x, y)
rvec3 cameraDirection(real x, real y)
{
    precise rvec3 direction = cameraRawDirection(x, y);
    return normalized3(direction, numbers[CAMERA_RAY_NUMBERS + CAMERA_EPSILON]);
}

#endif
