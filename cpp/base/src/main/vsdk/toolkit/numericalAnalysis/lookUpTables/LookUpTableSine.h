#ifndef __LOOK_UP_TABLE_SINE__
#define __LOOK_UP_TABLE_SINE__

/**
Precomputed sin() values over one full period [0, 2*pi), sampled at SIZE
equally spaced points. Lets callers replace a sin(2*pi*fraction) evaluation
with a single array lookup.
*/
class LookUpTableSine {
  public:
    static constexpr int SIZE = 1000;

  private:
    double table[SIZE];

  public:
    LookUpTableSine();
    LookUpTableSine(int numberOfApproximationDecimals);
    double eval(double fraction) const;
};

/**
Returns sin(2*pi*fraction) for fraction in [0, 1), via table lookup.
Other fractions give the first or the last value of the table.
*/
inline double LookUpTableSine::eval(double fraction) const
{
    int index = (int)(fraction * SIZE);
    if ( index < 0 ) {
        index = 0;
    }
    else if ( index >= SIZE ) {
        index = SIZE - 1;
    }
    return table[index];
}

#endif
