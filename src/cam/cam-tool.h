// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM tool definition
 *
 * A CamTool describes a physical cutting or engraving tool and the speeds/feeds
 * (or power/speed for beam-based machines) associated with it.  Tools are part of
 * the job's tool library and referenced by operations.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_TOOL_H
#define SEEN_INKSCAPE_CAM_TOOL_H

#include <string>
#include "cam-types.h"

namespace Inkscape {
namespace CAM {

/**
 * Represents a single cutting/machining tool.
 *
 * All linear dimensions are in millimetres; speeds are in mm/min;
 * power is 0–100 % (percentage of maximum); spindle speed is in RPM.
 */
struct CamTool {
    std::string id;          ///< Unique identifier within the job (e.g. "T1")
    std::string name;        ///< Human-readable label (e.g. "6mm Flat End Mill")
    ToolType    type{ToolType::KERF_CUTTER};

    // -----------------------------------------------------------------------
    // Geometry (all in mm)
    // -----------------------------------------------------------------------
    double diameter{0.0};    ///< Cutting diameter / kerf width
    double flute_length{0.0};///< Flute / cutting length (mills only)
    double shank_diameter{0.0};

    // -----------------------------------------------------------------------
    // Cutting parameters
    // -----------------------------------------------------------------------
    double feed_rate{1000.0};      ///< Linear feed rate  (mm/min)
    double plunge_rate{300.0};     ///< Plunge / pierce feed rate (mm/min)
    double spindle_speed{0.0};     ///< Spindle RPM (0 = not applicable)
    double power_percent{100.0};   ///< Beam/torch power   0–100 %
    double pierce_delay{0.0};      ///< Plasma/waterjet pierce dwell (seconds)

    // -----------------------------------------------------------------------
    // Depth / pass parameters
    // -----------------------------------------------------------------------
    double cut_depth{0.0};         ///< Total depth of cut (mm, negative = below stock top)
    double pass_depth{0.0};        ///< Maximum depth per pass (0 = single pass)

    // -----------------------------------------------------------------------
    // Helpers
    // -----------------------------------------------------------------------
    bool is_sheet_cutting() const {
        return type == ToolType::KERF_CUTTER;
    }
};

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_TOOL_H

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
