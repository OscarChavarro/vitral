package interiors.server;

import interiors.radiosity.RadiosityJob;
import java.util.List;

/** The calculations of light, from the first one that was asked to the last one */
record JobList(List<RadiosityJob> jobs)
{
}
