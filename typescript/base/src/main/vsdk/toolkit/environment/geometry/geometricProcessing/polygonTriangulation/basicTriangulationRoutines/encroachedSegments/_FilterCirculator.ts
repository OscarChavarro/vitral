// Copyright (c) 2003-2004  INRIA Sophia-Antipolis (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Laurent RINEAU

/** Circulator that only stops at the positions for which the predicate holds. */
export class _FilterCirculator<Circulator extends _FilterCirculator.Circulator<Circulator>> {
    private readonly isNull: boolean;
    private readonly predicate: _FilterCirculator.Predicate<Circulator>;
    private readonly position: Circulator;

    /** A copy without `isNull` searches the first position that is accepted. */
    public constructor(c: Circulator, p: _FilterCirculator.Predicate<Circulator>, isNull?: boolean) {
        this.predicate = p;
        this.position = c.copy();
        if (isNull !== undefined) {
            this.isNull = isNull;
        } else if (this.predicate.test(this.position)) {
            this.isNull = false;
        } else {
            const end = c.copy();
            do {
                this.position.increment();
            } while (!this.predicate.test(this.position) && !end.equals(this.position));
            this.isNull = end.equals(this.position);
        }
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _FilterCirculator<Circulator> {
        return new _FilterCirculator<Circulator>(this.position, this.predicate, this.isNull);
    }

    public isEmpty(): boolean {
        return this.isNull;
    }

    /// BORROW: `otherRef`: valid during the call
    public equals(otherRef: _FilterCirculator<Circulator>): boolean {
        return this.isNull === otherRef.isNull && this.position.equals(otherRef.position);
    }

    public increment(): void {
        do {
            this.position.increment();
        } while (!this.predicate.test(this.position));
    }

    /** The circulator that is being filtered. */
    public base(): Circulator {
        return this.position;
    }
}

export namespace _FilterCirculator {
    /** What is needed from the circulator that is being filtered. */
    export interface Circulator<Self> {
        copy(): Self;
        increment(): void;
        equals(other: Self): boolean;
    }

    export interface Predicate<C> {
        test(c: C): boolean;
    }
}
