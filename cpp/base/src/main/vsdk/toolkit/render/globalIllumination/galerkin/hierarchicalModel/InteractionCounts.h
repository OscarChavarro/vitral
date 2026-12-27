#ifndef __INTERACTION_COUNTS__
#define __INTERACTION_COUNTS__

/**
How many links there are of each type, by whether the receiver and the source
are clusters. The solver has one (see Interaction), and a thread that creates
and removes links has its own, that is added to it afterwards.
*/
class InteractionCounts {
  private:
    int clusterToCluster;
    int clusterToSurface;
    int surfaceToCluster;
    int surfaceToSurface;

  public:
    InteractionCounts() : clusterToCluster(0), clusterToSurface(0), surfaceToCluster(0), surfaceToSurface(0) {}

    /**
    @param change 1 for a new link, -1 for a removed one
    */
    void
    count(bool receiverIsCluster, bool sourceIsCluster, int change)
    {
        if ( receiverIsCluster ) {
            (sourceIsCluster ? clusterToCluster : surfaceToCluster) += change;
        } else {
            (sourceIsCluster ? clusterToSurface : surfaceToSurface) += change;
        }
    }

    void
    add(const InteractionCounts &other)
    {
        clusterToCluster += other.clusterToCluster;
        clusterToSurface += other.clusterToSurface;
        surfaceToCluster += other.surfaceToCluster;
        surfaceToSurface += other.surfaceToSurface;
    }

    int getTotal() const { return clusterToCluster + clusterToSurface + surfaceToCluster + surfaceToSurface; }
    int getClusterToCluster() const { return clusterToCluster; }
    int getClusterToSurface() const { return clusterToSurface; }
    int getSurfaceToCluster() const { return surfaceToCluster; }
    int getSurfaceToSurface() const { return surfaceToSurface; }
};

#endif
