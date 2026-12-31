/* -*- mode: c++; indent-tabs-mode: nil -*- */
/*
    QC_GEOSSTRtree.h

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

#ifndef _QORE_QC_GEOSSTRTREE_H
#define _QORE_QC_GEOSSTRTREE_H

#include "geos-module.h"
#include "QC_GEOSGeometry.h"

#include <memory>
#include <vector>

struct TreeEntry {
    QoreObject* geomObj;    // strong ref to geometry QoreObject
    QoreGEOSGeometry* geom; // strong ref to the geometry, which nearest queries read
    QoreValue item;         // user data associated with the geometry

    TreeEntry(QoreObject* go, QoreGEOSGeometry* g, QoreValue it) : geomObj(go), geom(g), item(it) {
        geomObj->ref();
        geom->ref();
        item.refSelf();
    }

    ~TreeEntry() {
        geomObj->deref(nullptr);
        geom->deref(nullptr);
        item.discard(nullptr);
    }
};

// Items of a tree, each with a reference of its own; the references that are left are released by the destructor
class TreeItems {
public:
    DLLLOCAL TreeItems(ExceptionSink* xsink) : xsink(xsink) {
    }

    DLLLOCAL ~TreeItems() {
        for (auto& i : items) {
            i.discard(xsink);
        }
    }

    DLLLOCAL void add(QoreValue item) {
        items.push_back(item);
        item.refSelf();
    }

    // returns the items as a list; desc is the operation in a cancellation exception
    DLLLOCAL QoreListNode* getList(const char* desc);

private:
    ExceptionSink* xsink;
    std::vector<QoreValue> items;
};

// All access to the tree and to its entries is made with the lock held, as GEOS builds the index in the first search.
// No Qore code runs, no value is released and no exception is raised while the lock is held.
//
// GEOS takes no more items when it has built the index.  An entry that is added later is only kept in the list of
// entries; the next search makes a new tree from all entries, which replaces the old one when it is complete.
class QoreGEOSSTRtree : public AbstractPrivateData {
public:
    DLLLOCAL QoreGEOSSTRtree(int nodeCapacity = 10) : nodeCapacity(nodeCapacity) {
        GEOSContextHandle_t ctx = geos_get_context();
        tree = GEOSSTRtree_create_r(ctx, nodeCapacity);
    }

    // called when the last reference is released: no other thread can use the tree
    DLLLOCAL virtual ~QoreGEOSSTRtree() {
        if (tree) {
            GEOSSTRtree_destroy_r(geos_get_context(), tree);
        }
        // entries are cleaned up by vector destructor calling TreeEntry destructors
        for (auto& entry : entries) {
            delete entry;
        }
    }

    // false if GEOS did not create the tree
    DLLLOCAL bool isValid() const {
        return tree;
    }

    // Adds an entry and takes it over from the holder; returns false without any change in case of an error
    DLLLOCAL bool insert(std::unique_ptr<TreeEntry>& entry);

    // Adds the items whose envelopes intersect that of the geometry; returns false in case of an error
    DLLLOCAL bool query(const GEOSGeometry* geom, TreeItems& items);

    // Adds all items; returns false in case of an error
    DLLLOCAL bool iterate(TreeItems& items);

    // Returns the item of the nearest entry with a reference for the caller, or no value if there is no such entry or
    // in case of an error; failed is set in the latter case
    DLLLOCAL QoreValue nearest(const GEOSGeometry* geom, bool& failed);

#if GEOS_VERSION_MAJOR > 3 || (GEOS_VERSION_MAJOR == 3 && GEOS_VERSION_MINOR >= 12)
    // Builds the index; returns false in case of an error
    DLLLOCAL bool build();
#endif

    DLLLOCAL size_t size() const {
        AutoLocker al(lock);
        return entries.size();
    }

private:
    mutable QoreThreadLock lock;
    GEOSSTRtree* tree = nullptr;
    int nodeCapacity;
    std::vector<TreeEntry*> entries;
    // set if GEOS has an item to index; it ignores items with empty geometries
    bool hasItems = false;
    // set if the index has been built, which GEOS does in the first search in a tree with items
    bool indexBuilt = false;
    // set if the next search must make a new tree: entries have been added since the index was built, or GEOS reported
    // an error in a search, which can have left an incomplete index
    bool outdated = false;

    // The following methods are called with the lock held

    // Makes a new tree if the tree is outdated; returns false without any change in case of an error
    DLLLOCAL bool update();

    // Must be called before a call that builds the index; returns false in case of an error
    DLLLOCAL bool prepareSearch() {
        if (!update()) {
            return false;
        }
        indexBuilt = hasItems;
        return true;
    }

    // Must be called after a call that builds the index; returns ok
    DLLLOCAL bool endSearch(bool ok) {
        if (!ok) {
            outdated = hasItems;
        }
        return ok;
    }
};

#endif
