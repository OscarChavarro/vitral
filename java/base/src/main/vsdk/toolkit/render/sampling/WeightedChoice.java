package vsdk.toolkit.render.sampling;

import java.util.Arrays;

/**
Random choice of one element of a list in proportion to its weight: a light
source by its emitted power or by its importance at a point, for example.
The elements are the ones of `add`, in order, from 0 on.
*/
public final class WeightedChoice {
    private double[] weights;
    private int numberOfWeights;
    private double total;

    public WeightedChoice()
    {
        weights = new double[0];
        numberOfWeights = 0;
        total = 0.0;
    }

    public void clear()
    {
        numberOfWeights = 0;
        total = 0.0;
    }

    public void add(double weight)
    {
        if ( numberOfWeights == weights.length ) {
            weights = Arrays.copyOf(weights, numberOfWeights > 0 ? 2 * numberOfWeights : 16);
        }
        weights[numberOfWeights] = weight;
        numberOfWeights++;
        total += weight;
    }

    public int size()
    {
        return numberOfWeights;
    }

    public double getWeight(int i)
    {
        return weights[i];
    }

    public double getTotal()
    {
        return total;
    }

    /**
    @param inOutVariateRef one-element holder, uniform in [0, 1]; on return it
    holds a new uniform variate, that the caller can use to sample the chosen
    element
    @param outProbabilityRef one-element holder of the one of the chosen element
    @return the chosen element, or -1 (and nothing changes) if there is none
    */
    /// BORROW: `inOutVariateRef`, `outProbabilityRef`: valid during the call.
    public int sample(double[] inOutVariateRef, double[] outProbabilityRef)
    {
        final int n = size();
        if ( n == 0 ) {
            return -1;
        }
        final double target = inOutVariateRef[0] * total;
        int i = 0;
        double sum = weights[0];
        // The last element also takes the rounding error of the sums
        while ( target > sum && i + 1 < n ) {
            i++;
            sum += weights[i];
        }
        final double probability = weights[i] / total;
        inOutVariateRef[0] = (inOutVariateRef[0] - (sum - weights[i]) / total) / probability;
        outProbabilityRef[0] = probability;
        return i;
    }
}
