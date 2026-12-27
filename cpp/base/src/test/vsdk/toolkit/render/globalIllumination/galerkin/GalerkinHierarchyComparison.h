#ifndef __GALERKIN_HIERARCHY_COMPARISON__
#define __GALERKIN_HIERARCHY_COMPARISON__

#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"

/** The same elements, with the same ids, light and lists of links */
inline void
expectSameHierarchy(const GalerkinState *a, const GalerkinState *b) {
    // The numbers of the elements follow the order of their creation, which the
    // waves change: the hierarchies are compared from the roots
    ASSERT_EQ(a->getElements()->size(), b->getElements()->size());
    java::ArrayList<const GalerkinElement *> left;
    java::ArrayList<const GalerkinElement *> right;
    left.add(a->getTopCluster());
    right.add(b->getTopCluster());
    const int offset = b->getTopCluster()->getId() - a->getTopCluster()->getId();
    for ( long int i = 0; i < left.size(); i++ ) {
        const GalerkinElement *x = left.get(i);
        const GalerkinElement *y = right.get(i);
        ASSERT_EQ(x->getId() + offset, y->getId());
        ASSERT_EQ(x->isCluster(), y->isCluster());
        ASSERT_EQ(x->getBasisSize(), y->getBasisSize());
        ASSERT_EQ(x->getBasisUsed(), y->getBasisUsed());
        for ( int k = 0; k < x->getBasisSize(); k++ ) {
            ASSERT_TRUE(x->getRadiance()[k].getR() == y->getRadiance()[k].getR());
            ASSERT_TRUE(x->getRadiance()[k].getG() == y->getRadiance()[k].getG());
            ASSERT_TRUE(x->getRadiance()[k].getB() == y->getRadiance()[k].getB());
        }
        ASSERT_EQ(x->getNumberOfInteractions(), y->getNumberOfInteractions());
        for ( int k = 0; k < x->getNumberOfInteractions(); k++ ) {
            const Interaction *p = x->getInteraction(k);
            const Interaction *q = y->getInteraction(k);
            ASSERT_EQ(p->getSourceElement()->getId() + offset, q->getSourceElement()->getId());
            ASSERT_EQ(p->getVisibility(), q->getVisibility());
            const int coefficients = p->getNumberOfBasisFunctionsOnReceiver() * p->getNumberOfBasisFunctionsOnSource();
            ASSERT_EQ(coefficients, q->getNumberOfBasisFunctionsOnReceiver() * q->getNumberOfBasisFunctionsOnSource());
            for ( int c = 0; c < coefficients; c++ ) {
                ASSERT_TRUE(p->getK()[c] == q->getK()[c]);
            }
            ASSERT_TRUE(p->getDeltaK() == q->getDeltaK());
        }
        const java::ArrayList<GalerkinElement *> *irregularLeft = x->getIrregularSubElements();
        const java::ArrayList<GalerkinElement *> *irregularRight = y->getIrregularSubElements();
        ASSERT_EQ(irregularLeft == nullptr, irregularRight == nullptr);
        for ( long int k = 0; irregularLeft != nullptr && k < irregularLeft->size(); k++ ) {
            left.add(irregularLeft->get(k));
            right.add(irregularRight->get(k));
        }
        ASSERT_EQ(x->getRegularSubElements() == nullptr, y->getRegularSubElements() == nullptr);
        for ( int k = 0; x->getRegularSubElements() != nullptr && k < 4; k++ ) {
            left.add(x->getRegularSubElements()[k]);
            right.add(y->getRegularSubElements()[k]);
        }
    }
}

#endif
