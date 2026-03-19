// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM machine definition
 *
 * A CamMachine captures the physical characteristics and limits of the CNC
 * machine being programmed.  It is serialised as part of the SVG job.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_MACHINE_H
#define SEEN_INKSCAPE_CAM_MACHINE_H

#include <string>
#include "cam-types.h"

namespace Inkscape {
namespace CAM {

/**
 * Describes the CNC machine being targeted by a CAM job.
 *
 * All dimensions are in millimetres.  Velocity limits are in mm/min.
 */
struct CamMachine {
    std::string name{"My Machine"};

    MachineType type{MachineType::LASER};

    // Work envelope (mm)
    double bed_width{1000.0};
    double bed_height{1000.0};
    double bed_depth{0.0};       ///< Z travel (0 for sheet machines)

    // Velocity / acceleration limits
    double max_feed_rate{10000.0};    ///< mm/min
    double max_plunge_rate{1000.0};   ///< mm/min (Z axis)

    // Safe / retract height (mm above stock surface)
    double safe_z{5.0};

    // Post-processor to use (filename without extension)
    std::string post_processor{"grbl"};

    // G-code preamble / postamble overrides (optional; empty = use post defaults)
    std::string preamble;
    std::string postamble;

    // -----------------------------------------------------------------------
    // Helpers
    // -----------------------------------------------------------------------
    bool is_sheet_cutting() const {
        return type == MachineType::LASER
            || type == MachineType::PLASMA
            || type == MachineType::WATERJET;
    }

    bool has_z_axis() const {
        return !is_sheet_cutting() && type != MachineType::LATHE;
    }
};

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_MACHINE_H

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
