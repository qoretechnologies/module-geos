/* -*- mode: c++; indent-tabs-mode: nil -*- */
/*
    QC_GEOSPreparedGeometry.h

    Qore Programming Language

    Copyright (C) 2026 Qore Technologies, s.r.o.

    Permission is hereby granted, free of charge, to any person obtaining a
    copy of this software and associated documentation files (the "Software"),
    to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense,
    and/or sell copies of the Software, and to permit persons to whom the
    Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in
    all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
    FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.
*/

#ifndef _QORE_QC_GEOSPREPAREDGEOMETRY_H
#define _QORE_QC_GEOSPREPAREDGEOMETRY_H

#include "geos-module.h"

class QoreGEOSPreparedGeometry : public AbstractPrivateData {
public:
    // pg: the prepared geometry
    // geom: the geometry that pg was made from, which GEOS reads as long as pg exists; nobody else uses it
    // both are destroyed with this object
    DLLLOCAL QoreGEOSPreparedGeometry(const GEOSPreparedGeometry* pg, GEOSGeometry* geom) : prep(pg), geom(geom) {
    }

    DLLLOCAL virtual ~QoreGEOSPreparedGeometry() {
        GEOSContextHandle_t ctx = geos_get_context();
        GEOSPreparedGeom_destroy_r(ctx, prep);
        GEOSGeom_destroy_r(ctx, geom);
    }

    // calls f with the prepared geometry while no other thread uses it: GEOS builds indexes in it when they are needed
    template <typename F>
    DLLLOCAL auto locked(F f) {
        AutoLocker al(lock);
        return f(prep);
    }

private:
    QoreThreadLock lock;
    const GEOSPreparedGeometry* prep;
    GEOSGeometry* geom;
};

#endif
