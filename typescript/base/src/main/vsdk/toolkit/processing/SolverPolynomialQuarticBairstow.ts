import { Double } from "../../../java/lang/Double.js";
import { platformPrint, platformPrintln } from "../../../java/lang/_PlatformConsole.js";
import { ProcessingElement } from "./ProcessingElement.js";

/** Literal port of Java's legacy Bairstow quartic solver. */
export class SolverPolynomialQuarticBairstow extends ProcessingElement {
    private real: number[];
    private img: number[];

    public constructor();
    public constructor(a4: number, a3: number, a2: number, a1: number, a0: number);
    public constructor(a4?: number, a3?: number, a2?: number, a1?: number, a0?: number) {
        super();
        if (a4 === undefined || a3 === undefined || a2 === undefined || a1 === undefined || a0 === undefined) {
            this.real = new Array<number>(4).fill(0);
            this.img = new Array<number>(4).fill(0);
            return;
        }
        const a = [a0, a1, a2, a3, a4];
        this.real = new Array<number>(a.length).fill(0);
        this.img = new Array<number>(a.length).fill(0);
        this.Bairstow(a, -1, -1, this.real, this.img);
    }

    public getReal(): number[] {
        return this.real;
    }
    public setReal(aRes: number[]): void {
        this.real = aRes;
    }
    public getImg(): number[] {
        return this.img;
    }
    public setImg(aImg: number[]): void {
        this.img = aImg;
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
    public Bairstow(a: number[], r0: number, s0: number, re: number[], im: number[]): void {
        let n = a.length;
        let iter = 0;
        const b = new Array<number>(n).fill(0);
        const c = new Array<number>(n).fill(0);
        const T = 1e-12;
        let r = r0;
        let s = s0;
        const maxIter = 100;
        const maxTurns = 1000;
        const turnsPerStart = 100;

        for (iter = 0; iter < maxIter && n > 3; iter++) {
            let turns = 0;
            let converged = false;
            let bestR = r;
            let bestS = s;
            let bestResidual = Number.MAX_VALUE;

            while (!converged && turns < maxTurns) {
                this.derivedDivision(a, b, c, r, s, n);

                const residual = Math.abs(b[0]!) + Math.abs(b[1]!);
                if (residual < bestResidual) {
                    bestResidual = residual;
                    bestR = r;
                    bestS = s;
                }

                const det = c[2]! * c[2]! - c[3]! * c[1]!;
                turns++;
                if (residual === 0) {
                    converged = true;
                } else if (det === 0 || turns % turnsPerStart === 0) {
                    // No progress from here: start from other point
                    r = r0 + (0.7 * turns) / turnsPerStart + 0.3 * turns;
                    s = s0 - (1.3 * turns) / turnsPerStart;
                } else {
                    const dr = (-b[1]! * c[2]! + b[0]! * c[3]!) / det;
                    const ds = (-b[0]! * c[2]! + b[1]! * c[1]!) / det;
                    r += dr;
                    s += ds;
                    converged =
                        Math.abs(dr) <= T * Math.max(1, Math.abs(r)) && Math.abs(ds) <= T * Math.max(1, Math.abs(s));
                    if (converged) {
                        bestR = r;
                        bestS = s;
                    }
                }
            }
            r = bestR;
            s = bestS;
            this.derivedDivision(a, b, c, r, s, n);

            this.roots(r, s, re, im, n);
            n -= 2;
            for (let i = 0; i < n; i++) a[i] = b[i + 2]!;
            if (n < 4) break;
        }

        if (n === 3) {
            r = -a[1]! / a[2]!;
            s = -a[0]! / a[2]!;
            this.roots(r, s, re, im, n);
        } else {
            re[n - 1] = -a[0]! / a[1]!;
            im[n - 1] = 0;
        }

        for (let i = 1; i < re.length; i++) {
            this.real[i - 1] = re[i]!;
            this.img[i - 1] = im[i]!;
        }
    }

    public derivedDivision(a: number[], b: number[], c: number[], r: number, s: number, n: number): void {
        b[n - 1] = a[n - 1]!;
        b[n - 2] = a[n - 2]! + r * b[n - 1]!;
        c[n - 1] = b[n - 1]!;
        c[n - 2] = b[n - 2]! + r * c[n - 1]!;
        for (let i = n - 3; i >= 0; i--) {
            b[i] = a[i]! + r * b[i + 1]! + s * b[i + 2]!;
            c[i] = b[i]! + r * c[i + 1]! + s * c[i + 2]!;
        }
    }

    public print(x: number[], n: number): void {
        let i: number;
        for (i = n - 1; i >= 0; i--) {
            if (x[i]! > 0) {
                platformPrint("+ " + Double.toString(x[i]!) + "x" + i + " ");
            } else {
                platformPrint("- " + Double.toString(-x[i]!) + "x" + i + " ");
            }
        }
        platformPrintln("");
    }

    public print2(x: number[], n: number): void {
        let i: number;
        for (i = n - 1; i >= 2; i--) {
            if (x[i]! > 0) {
                platformPrint("+ " + Double.toString(x[i]!) + "x" + (i - 2) + " ");
            } else {
                platformPrint("- " + Double.toString(-x[i]!) + "x" + (i - 2) + " ");
            }
        }
        platformPrintln("Residuo = {" + Double.toString(x[1]!) + ", " + Double.toString(x[0]!) + "}");
    }

    public roots(r: number, s: number, re: number[], im: number[], n: number): void {
        const d = r * r + 4 * s;
        if (d > 0) {
            re[n - 1] = (r + Math.sqrt(d)) / 2;
            re[n - 2] = (r - Math.sqrt(d)) / 2;
            im[n - 1] = 0;
            im[n - 2] = 0;
        } else {
            re[n - 1] = r / 2;
            re[n - 2] = re[n - 1]!;
            im[n - 1] = Math.sqrt(-d) / 2;
            im[n - 2] = -im[n - 1]!;
        }
    }
}
