// The surface point that the illumination modules evaluate, in the
// coordinates of the lights of the scene (world coordinates).
struct IlluminationPoint
{
    vec3 position;
    // Unit normal on the side of the viewer, after the bump map
    vec3 normal;
    // Unit vector from the point to the viewer
    vec3 viewDirection;
};
