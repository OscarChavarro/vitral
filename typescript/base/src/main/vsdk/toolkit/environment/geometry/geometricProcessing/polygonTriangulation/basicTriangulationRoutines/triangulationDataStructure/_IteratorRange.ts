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

/** Sequence that can be traversed with a `for ... of`. */
export class _IteratorRange<E> implements Iterable<E> {
    private readonly first: _SequenceIterator<E>;
    private readonly pastTheEnd: _SequenceIterator<E>;

    public constructor(begin: _SequenceIterator<E>, end: _SequenceIterator<E>) {
        this.first = begin;
        this.pastTheEnd = end;
    }

    public *[Symbol.iterator](): IterableIterator<E> {
        /// OWN: released at the end of this function
        for (const position = this.first.copy(); !position.equals(this.pastTheEnd); position.increment()) {
            yield position.get();
        }
    }
}
