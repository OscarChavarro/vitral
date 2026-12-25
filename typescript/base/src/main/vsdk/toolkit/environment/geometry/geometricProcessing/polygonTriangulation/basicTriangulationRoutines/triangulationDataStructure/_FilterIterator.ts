// Copyright (c) 2003
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//
//
// Author(s)     : Michael Hoffmann <hoffmann@inf.ethz.ch>
//                 Lutz Kettner <kettner@mpi-sb.mpg.de>
//                 Sylvain Pion

import type { _SequenceIterator } from "./_SequenceIterator.js";

/** Iterator that leaves out the positions for which the predicate holds. */
export class _FilterIterator<E> implements _SequenceIterator<E> {
    private readonly pastTheEnd: _SequenceIterator<E>;
    private readonly position: _SequenceIterator<E>;
    private readonly isAccepted: _FilterIterator.Predicate<E>;

    /** It starts at the end when there is no `start`. */
    public constructor(
        end: _SequenceIterator<E>,
        predicate: _FilterIterator.Predicate<E>,
        start?: _SequenceIterator<E>,
    ) {
        this.pastTheEnd = end;
        this.position = (start ?? end).copy();
        this.isAccepted = predicate;
        if (start !== undefined) {
            while (!this.position.equals(this.pastTheEnd) && this.isAccepted.test(this.position.get())) {
                this.position.increment();
            }
        }
    }

    /// OWN (return): new object; the caller owns it
    public copy(): _FilterIterator<E> {
        return new _FilterIterator<E>(this.pastTheEnd, this.isAccepted, this.position);
    }

    public increment(): void {
        do {
            this.position.increment();
        } while (!this.position.equals(this.pastTheEnd) && this.isAccepted.test(this.position.get()));
    }

    public get(): E {
        return this.position.get();
    }

    /// BORROW: `otherRef`: valid during the call
    public equals(otherRef: _FilterIterator<E>): boolean {
        return this.position.equals(otherRef.position);
    }
}

export namespace _FilterIterator {
    export interface Predicate<E> {
        test(element: E): boolean;
    }
}
