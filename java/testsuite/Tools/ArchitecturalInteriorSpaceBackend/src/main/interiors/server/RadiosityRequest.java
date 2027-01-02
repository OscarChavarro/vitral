package interiors.server;

import interiors.radiosity.RadiosityDevice;
import interiors.radiosity.RadiosityQuality;

/**
The body of a request of radiosity.

@param quality null for a draft
@param device null for the GPU
*/
record RadiosityRequest(RadiosityQuality quality, RadiosityDevice device)
{
}
