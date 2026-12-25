import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
Random choice of one element of a list in proportion to its weight: a light
source by its emitted power or by its importance at a point, for example.
The elements are the ones of `add`, in order, from 0 on.
*/
export class WeightedChoice {
    private readonly weights: ArrayList<number> = new ArrayList<number>();
    private total = 0.0;

    public clear(): void {
        this.weights.clear();
        this.total = 0.0;
    }

    public add(weight: number): void {
        this.weights.add(weight);
        this.total += weight;
    }

    public size(): number {
        return this.weights.size();
    }

    public getWeight(i: number): number {
        return this.weights.get(i);
    }

    public getTotal(): number {
        return this.total;
    }

    /**
    @param inOutVariateRef uniform in [0, 1]; on return it holds a new uniform
    variate, that the caller can use to sample the chosen element
    @param outProbabilityRef of the chosen element
    @return the chosen element, or -1 (and nothing changes) if there is none
    */
    /// BORROW: `inOutVariateRef`, `outProbabilityRef`: valid during the call
    public sample(inOutVariateRef: number[], outProbabilityRef: number[]): number {
        const n = this.size();
        if (n === 0) {
            return -1;
        }
        const target = inOutVariateRef[0]! * this.total;
        let i = 0;
        let sum = this.weights.get(0);
        // The last element also takes the rounding error of the sums
        while (target > sum && i + 1 < n) {
            i++;
            sum += this.weights.get(i);
        }
        const probability = this.weights.get(i) / this.total;
        inOutVariateRef[0] = (inOutVariateRef[0]! - (sum - this.weights.get(i)) / this.total) / probability;
        outProbabilityRef[0] = probability;
        return i;
    }
}
