package vsdk.toolkit.render.sampling;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLe;

/**
Port of `cpp/base/src/test/vsdk/toolkit/render/sampling/SamplingTest.cpp`;
each test method has the name of its cpp test.
*/
class SamplingTest
{
    @Test
    void given_weights_when_sampling_then_theChoiceFollowsThemAndTheVariateIsRescaled()
    {
        WeightedChoice choice = new WeightedChoice();
        choice.add(1.0);
        choice.add(3.0);
        int count = 0;
        for ( int i = 0; i < 1000; i++ ) {
            double[] x = {(i + 0.5) / 1000.0};
            double[] probability = {0.0};
            final int chosen = choice.sample(x, probability);
            count += chosen;
            expectDoubleEq(chosen == 0 ? 0.25 : 0.75, probability[0]);
            expectGe(x[0], -1e-12);
            expectLe(x[0], 1.0 + 1e-12);
        }
        expectEq(750, count);
    }

    @Test
    void given_noElements_when_sampling_then_nothingIsChosen()
    {
        WeightedChoice choice = new WeightedChoice();
        double[] x = {0.5};
        double[] probability = {7.0};
        expectEq(-1, choice.sample(x, probability));
        expectDoubleEq(0.5, x[0]);
        expectDoubleEq(7.0, probability[0]);
    }

    @Test
    void given_twoTechniques_when_weighting_then_theWeightsAddToOne()
    {
        final double light = MultipleImportanceSampling.power(4 * 0.2);
        final double bsdf = MultipleImportanceSampling.power(1 * 0.6);
        expectDoubleEq(1.0,
            MultipleImportanceSampling.weight(light, bsdf) + MultipleImportanceSampling.weight(bsdf, light));
        expectGt(MultipleImportanceSampling.weight(light, bsdf), 0.5);
    }

    @Test
    void given_aVertexReached_when_goingBack_then_densitiesUseTheSameGeometry()
    {
        PathVertex vertex = new PathVertex();
        vertex.arrive(0.5, 0.8, 0.4, 4.0);
        expectDoubleEq(0.08, vertex.getGeometricFactor());
        expectDoubleEq(0.05, vertex.getPdfFromPrev());
        // With one direction density for both ways, only the cosine changes
        expectDoubleEq(PathVertex.areaDensity(0.5, 0.8, 4.0), vertex.previousAreaDensity(0.5, 0.4));
    }

    @Test
    void given_aChoice_when_cleared_then_onlyTheNewWeightsCount()
    {
        // 1. Arrange
        WeightedChoice choice = new WeightedChoice();
        choice.add(5.0);
        choice.add(7.0);
        double[] x = {0.75};
        double[] probability = {0.0};

        // Action
        choice.clear();
        final int cleared = choice.size();
        choice.add(2.0);
        final int chosen = choice.sample(x, probability);

        // Assert
        expectEq(0, cleared);
        expectEq(1, choice.size());
        expectDoubleEq(2.0, choice.getTotal());
        expectEq(0, chosen);
        expectDoubleEq(1.0, probability[0]);
        expectDoubleEq(0.75, x[0]);
    }
}
