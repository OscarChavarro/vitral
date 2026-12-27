#ifndef __LIGHT_TRANSPORT_ELEMENT__
#define __LIGHT_TRANSPORT_ELEMENT__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
What a QueuedLightTransport needs to know of an element, besides what the
QueuedLinkEvaluator has of it: its place in the hierarchy, and the numbers of
GalerkinBasis::pushPullRadiance. It is a copy, without pointers.
*/
class LightTransportElement final {
  private:
    int parent;
    int childNumber;
    int firstChild;
    int numberOfChildren;
    double inverseArea;
    double areaRatio;
    ColorRgb selfEmittedRadiance;

  public:
    LightTransportElement() :
        parent(-1), childNumber(0), firstChild(-1), numberOfChildren(0), inverseArea(0.0), areaRatio(0.0),
        selfEmittedRadiance() {}
    LightTransportElement(
        int inParent,
        int inChildNumber,
        int inFirstChild,
        int inNumberOfChildren,
        double inInverseArea,
        double inAreaRatio,
        const ColorRgb &inSelfEmittedRadiance) :
        parent(inParent), childNumber(inChildNumber), firstChild(inFirstChild), numberOfChildren(inNumberOfChildren),
        inverseArea(inInverseArea), areaRatio(inAreaRatio), selfEmittedRadiance(inSelfEmittedRadiance) {}

    /** The number of the parent, or -1 for the top cluster and for the elements out of the hierarchy */
    int getParent() const { return parent; }
    /** Of a surface element below other one, its place among the four children: the filter to use */
    int getChildNumber() const { return childNumber; }
    /**
    Of a cluster, the place of its first child in the list of the children of
    the clusters. Of a surface element, the number of the first of its four
    children, that are consecutive, or -1
    */
    int getFirstChild() const { return firstChild; }
    int getNumberOfChildren() const { return numberOfChildren; }
    /** One over its area */
    double getInverseArea() const { return inverseArea; }
    /** Its area over the one of its parent */
    double getAreaRatio() const { return areaRatio; }
    const ColorRgb &getSelfEmittedRadiance() const { return selfEmittedRadiance; }
};

#endif
