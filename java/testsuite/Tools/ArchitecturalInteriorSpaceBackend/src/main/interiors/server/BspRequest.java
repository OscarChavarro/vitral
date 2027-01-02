package interiors.server;

import interiors.acoustics.AcousticSettings;

/**
The body of a request to divide the space.

@param walls whether the outside of the walls enters too; null for only what looks to inner air
@param furniture null for the pieces that sound
*/
record BspRequest(Boolean walls, Boolean furniture)
{
    AcousticSettings toSettings()
    {
        return AcousticSettings.of(walls, furniture);
    }
}
