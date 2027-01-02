package interiors.radiosity;

import java.util.List;

/**
A calculation of the light of an environment, as it is now.

@param name of the environment
@param iteration the last one that began, from 1; 0 before the first one
@param message why it ended without a solution; null for the others
@param log the last lines of the program
*/
public record RadiosityJob(String id, String name, RadiosityQuality quality, RadiosityDevice device, JobState state,
    int iteration, int iterations, String message, List<String> log)
{
}
