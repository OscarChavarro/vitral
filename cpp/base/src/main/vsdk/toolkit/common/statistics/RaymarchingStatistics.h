#ifndef __RAYMARCHING_STATISTICS__
#define __RAYMARCHING_STATISTICS__

/**
Work of the rays that advance by steps, as `RenderRayStatistics` is that of the
rays of any renderer: always on, without shared state, one instance per thread
and added at the end.
*/
class RaymarchingStatistics {
  private:
    long long rays;
    long long steps;
    long long distanceEvaluations;
    long long raysAtStepLimit;

  public:
    RaymarchingStatistics() : rays(0), steps(0), distanceEvaluations(0), raysAtStepLimit(0) {}

    void clear() { *this = RaymarchingStatistics(); }

    /** Adds the counters of other (for instance, of a worker thread) */
    void add(const RaymarchingStatistics& other)
    {
        rays += other.rays;
        steps += other.steps;
        distanceEvaluations += other.distanceEvaluations;
        raysAtStepLimit += other.raysAtStepLimit;
    }

    /**
    @param raySteps positions of the ray that were tested, over all the bodies
    @param evaluations distances computed, at least one per step
    @param atStepLimit the ray was abandoned before its end
    */
    void recordRay(long long raySteps, long long evaluations, bool atStepLimit)
    {
        rays++;
        steps += raySteps;
        distanceEvaluations += evaluations;
        raysAtStepLimit += atStepLimit ? 1 : 0;
    }

    long long getRays() const { return rays; }
    long long getSteps() const { return steps; }
    long long getDistanceEvaluations() const { return distanceEvaluations; }
    long long getRaysAtStepLimit() const { return raysAtStepLimit; }
};

#endif
