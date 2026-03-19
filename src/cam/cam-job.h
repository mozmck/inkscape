// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM job – top-level container for all CAM data associated with a document
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_JOB_H
#define SEEN_INKSCAPE_CAM_JOB_H

#include <string>
#include <vector>
#include <algorithm>
#include "cam-machine.h"
#include "cam-tool.h"
#include "cam-operation.h"

namespace Inkscape {
namespace CAM {

/**
 * Top-level container for all CAM data attached to an Inkscape document.
 *
 * The job holds:
 *  - A machine description
 *  - A tool library
 *  - An ordered list of operations
 *
 * The job is serialised into the SVG document's <defs> section using the
 * `inkscape:cam` XML namespace so that standard SVG viewers simply ignore it.
 */
struct CamJob {
    std::string name{"Untitled Job"};

    CamMachine machine;

    std::vector<CamTool>      tools;
    std::vector<CamOperation> operations;

    // -----------------------------------------------------------------------
    // Convenience helpers
    // -----------------------------------------------------------------------

    /** Find a tool by its id.  Returns nullptr if not found. */
    CamTool *find_tool(const std::string &id) {
        auto it = std::find_if(tools.begin(), tools.end(),
                               [&id](const CamTool &t){ return t.id == id; });
        return (it != tools.end()) ? &*it : nullptr;
    }

    const CamTool *find_tool(const std::string &id) const {
        auto it = std::find_if(tools.cbegin(), tools.cend(),
                               [&id](const CamTool &t){ return t.id == id; });
        return (it != tools.cend()) ? &*it : nullptr;
    }

    /** Return the next unique tool id string (T1, T2, …). */
    std::string next_tool_id() const {
        return "T" + std::to_string(tools.size() + 1);
    }

    /** Return the next unique operation id string (op1, op2, …). */
    std::string next_operation_id() const {
        return "op" + std::to_string(operations.size() + 1);
    }

    /** Sort operations by their order field. */
    void sort_operations() {
        std::sort(operations.begin(), operations.end(),
                  [](const CamOperation &a, const CamOperation &b){
                      return a.order < b.order;
                  });
    }
};

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_JOB_H

/*
  Local Variables:
  mode:c++
  c-file-style:"stroustrup"
  c-file-offsets:((innamespace . 0)(inline-open . 0)(case-label . +))
  indent-tabs-mode:nil
  fill-column:99
  End:
*/
// vim: filetype=cpp:expandtab:shiftwidth=4:tabstop=8:softtabstop=4:fileencoding=utf-8:textwidth=99 :
