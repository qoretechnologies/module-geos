/* -*- mode: c++; indent-tabs-mode: nil -*- */
/*
    QC_GEOSGeoJSONWriter.h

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

#ifndef _QORE_QC_GEOSGEOJSONWRITER_H
#define _QORE_QC_GEOSGEOJSONWRITER_H

#include "geos-module.h"

class QoreGEOSGeoJSONWriter : public AbstractPrivateData {
public:
    DLLLOCAL QoreGEOSGeoJSONWriter() {
        writer = GEOSGeoJSONWriter_create_r(geos_get_context());
    }

    DLLLOCAL virtual ~QoreGEOSGeoJSONWriter() {
        if (writer) {
            GEOSGeoJSONWriter_destroy_r(geos_get_context(), writer);
        }
    }

    // false if GEOS did not create the object
    DLLLOCAL bool isValid() const {
        return writer;
    }

    // calls f with the GEOS writer while no other thread uses it
    template <typename F>
    DLLLOCAL auto locked(F f) {
        AutoLocker al(lock);
        return f(writer);
    }

private:
    QoreThreadLock lock;
    GEOSGeoJSONWriter* writer;
};

#endif
