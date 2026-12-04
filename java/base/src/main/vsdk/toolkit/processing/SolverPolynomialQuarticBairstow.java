package vsdk.toolkit.processing;

/**
@author Leidy Alexandra Lozano Jacome, adapted from
http://www.mygnet.com
*/
public class SolverPolynomialQuarticBairstow extends ProcessingElement {
    private double real[];
    private double img[];

    public SolverPolynomialQuarticBairstow() {
        real = new double[4];
        img = new double[4];
    }

    public SolverPolynomialQuarticBairstow(double a4,double a3, double a2, 
    double a1, double a0)
    {
        double a[] ={a0, a1, a2, a3, a4};
    
        int n = a.length;
        real = new double[n];
        img = new double[n];

        Bairstow(a, -1, -1, real, img);
    }

    public double[] getReal() {
        return real;
    }

    public void setReal(double[] aRes) {
        real = aRes;
    }

    public double[] getImg() {
        return img;
    }

    public void setImg(double[] aImg) {
        img = aImg;
    }
    
    /**
    Finds the roots of the polynomial a[0] + a[1]*x + ... + a[n-1]*x^(n-1),
    taking out of it one quadratic factor x^2 - r*x - s each time.
    @param a coefficients, modified by this method
    @param r0 initial value for r
    @param s0 initial value for s
    @param re real part of the roots, from index 1
    @param im imaginary part of the roots, from index 1
    */
    public void
    Bairstow(double a[], double r0, double s0, double re[], double im[])
    {
        int n = a.length;
        int iter = 0;
        double b[] = new double[n];
        double c[] = new double[n];
        double T = 1e-12;
        double r = r0;
        double s = s0;
        double det;
        double ds;
        double dr;
        int MaxIter = 100;
        int MaxTurns = 1000;
        int TurnsPerStart = 100;
        int i;

        for ( iter = 0; iter < MaxIter && n > 3; iter++ ) {
            int turns = 0;
            boolean converged = false;
            double bestR = r;
            double bestS = s;
            double bestResidual = Double.MAX_VALUE;

            while ( !converged && turns < MaxTurns ) {
                derivedDivision(a, b, c, r, s, n);

                double residual = Math.abs(b[0]) + Math.abs(b[1]);
                if ( residual < bestResidual ) {
                    bestResidual = residual;
                    bestR = r;
                    bestS = s;
                }

                det = c[2]*c[2] - c[3]*c[1];
                turns++;
                if ( residual == 0 ) {
                    converged = true;
                }
                else if ( det == 0 || turns % TurnsPerStart == 0 ) {
                    // No progress from here: start from other point
                    r = r0 + 0.7*turns/TurnsPerStart + 0.3*turns;
                    s = s0 - 1.3*turns/TurnsPerStart;
                }
                else {
                    dr = (-b[1]*c[2] + b[0]*c[3])/det;
                    ds = (-b[0]*c[2] + b[1]*c[1])/det;

                    r = r+dr;
                    s = s+ds;
                    converged = Math.abs(dr) <= T*Math.max(1, Math.abs(r)) &&
                                Math.abs(ds) <= T*Math.max(1, Math.abs(s));
                    if ( converged ) {
                        bestR = r;
                        bestS = s;
                    }
                }
            }
            r = bestR;
            s = bestS;
            derivedDivision(a, b, c, r, s, n);

            roots(r, s, re, im, n);
                    /*    System.out.println("iter " +iter);
                          System.out.print("fn(x) = "); print(a, n);
                          System.out.print("fn-2(x) = "); print2(b, n);
                          System.out.println("f2(x) = x2 -(" +r + ")x -(" +s +")");*/

                n = n-2;

                for(i=0; i<n; i++)
                    a[i] = b[i+2];
                if (n < 4) break;

            }

            if ( n == 3 ) {
                //System.out.println("n = " + n);
                r = -a[1]/a[2];
                s = -a[0]/a[2];
                //print(a, n);
                roots(r, s, re, im, n);

            }
            else {
                re[n-1] = -a[0]/a[1];
                im[n-1] = 0;
            }
    
            for ( i = 1; i < re.length; i++ ) {
                //System.out.println( "X["+i+"]= " + re[i] + " j " + im[i]);
                real[i-1]=re[i];
                img[i-1]=im[i];
            }

        }

    public void
    derivedDivision(double a[], double b[], 
        double c[], double r, double s, int n)
    {
        int i;

        b[n-1] = a[n-1];
        b[n-2] = a[n-2] + r*b[n-1];

        c[n-1] = b[n-1];
        c[n-2] = b[n-2] + r*c[n-1];

        for ( i = n-3; i >= 0; i-- ) {
            b[i] = a[i] + r*b[i+1] + s*b[i+2];
            c[i] = b[i] + r*c[i+1] + s*c[i+2];
        }
    }

    public void
    print(double x[], int n)
    {
        int i;

        for (i = n - 1; i >= 0; i--) {
            if ( x[i] > 0 ) {
                System.out.print("+ " +x[i] + "x"+i+" ");
	    }
            else {
                System.out.print("- " + -x[i] + "x"+i+" ");
	    }
        }
        System.out.println("");
    }

    public void
    print2(double x[], int n)
    {
        int i;

        for (i = n - 1; i >= 2; i--) {
            if ( x[i] > 0 ) {
                System.out.print("+ " +x[i] + "x"+(i-2)+" ");
	    }
            else {
                System.out.print("- " + -x[i] + "x"+(i-2)+" ");
	    }
        }
        System.out.println("Residuo = {"+ x[1]+ ", " + x[0] + "}");
    }

    public void
    roots(double r, double s, double re[], double im[], int n)
    {
        double d = r*r + 4*s;

        if ( d > 0 ) {
            re[n-1] = (r + Math.sqrt(d))/2.0;
            re[n-2] = (r - Math.sqrt(d))/2.0;
            im[n-1] = 0;
            im[n-2] = 0;
        }
        else {
            re[n-1] = r/2.0;
            re[n-2] = re[n-1];
            im[n-1] = Math.sqrt(-d)/2.0;
            im[n-2] = -im[n-1];
        }
    }
}
