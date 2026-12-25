#ifndef K_D_QUERY__
#define K_D_QUERY__

template<typename T>
class KDQuery {
  private:
    const double *point;
    int wantedN;
    int foundN;
    bool notFilled;
    T **results;
    double *distances;
    double maximumDistance;
    double sqrRadius;
    short excludeFlags;

  public:

    KDQuery(): point(nullptr), wantedN(0), foundN(0), notFilled(false), results(nullptr),
        distances(nullptr), maximumDistance(0), sqrRadius(0), excludeFlags(0) {}

    const double *getPoint() const { return point; }
    void setPoint(const double *value) { point = value; }
    int getWantedN() const { return wantedN; }
    void setWantedN(int value) { wantedN = value; }
    int getFoundN() const { return foundN; }
    void setFoundN(int value) { foundN = value; }
    bool isNotFilled() const { return notFilled; }
    void setNotFilled(bool value) { notFilled = value; }
    T **getResults() const { return results; }
    void setResults(T **value) { results = value; }
    double *getDistances() const { return distances; }
    void setDistances(double *value) { distances = value; }
    double getMaximumDistance() const { return maximumDistance; }
    void setMaximumDistance(double value) { maximumDistance = value; }
    double getSqrRadius() const { return sqrRadius; }
    void setSqrRadius(double value) { sqrRadius = value; }
    short getExcludeFlags() const { return excludeFlags; }
    void setExcludeFlags(short value) { excludeFlags = value; }
};

#endif
