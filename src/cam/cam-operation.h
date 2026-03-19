// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM operation definition
 *
 * A CamOperation links one or more SVG paths to a machining strategy
 * (profile, pocket, drill, etc.) and a tool.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_OPERATION_H
#define SEEN_INKSCAPE_CAM_OPERATION_H

#include <string>
#include <vector>
#include "cam-types.h"

namespace Inkscape {
namespace CAM {

/**
 * A single CAM operation applied to a set of SVG elements.
 *
 * The operation references:
 *  - A tool (by tool id)
 *  - One or more SVG element ids whose paths define the toolpath boundary
 */
struct CamOperation {
    std::string id;       ///< Unique identifier within the job (e.g. "op1")
    std::string name;     ///< Human-readable label

    OperationType type{OperationType::PROFILE};

    /// Id of the CamTool to use (references CamJob::tools)
    std::string tool_id;

    /// SVG element ids whose geometry drives this operation
    std::vector<std::string> path_ids;

    // -----------------------------------------------------------------------
    // Operation-specific parameters
    // -----------------------------------------------------------------------

    /// Profile/contour: which side of the path to cut on
    CutSide cut_side{CutSide::ON};

    /// Profile/pocket: depth of cut below stock surface (mm, positive value)
    double depth{0.0};

    /// Pocket: amount of material to leave at the bottom (mm)
    double floor_stock{0.0};

    /// Profile: material bridge width (0 = no bridges)
    double bridge_width{0.0};

    /// Number of bridges per profile loop (0 = no bridges)
    int bridge_count{0};

    /// Override feed rate for this operation (0 = use tool default)
    double feed_rate_override{0.0};

    /// Override power for this operation (0 = use tool default)
    double power_override{0.0};

    /// Lead-in/lead-out radius (0 = sharp entry)
    double lead_radius{0.0};

    /// Whether this operation is enabled
    bool enabled{true};

    // -----------------------------------------------------------------------
    // Ordering
    // -----------------------------------------------------------------------

    /// Execution order index (ascending)
    int order{0};
};

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_OPERATION_H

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
