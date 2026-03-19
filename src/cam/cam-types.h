// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM module core type definitions
 *
 * Defines enumerations and basic value types used throughout the CAM module.
 * These types are intentionally plain data (no virtual methods, no GTK dependencies)
 * so they can be used in both the UI and the post-processor layers.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_TYPES_H
#define SEEN_INKSCAPE_CAM_TYPES_H

#include <string>

namespace Inkscape {
namespace CAM {

/**
 * Broad category of CNC machine.
 *
 * LASER, PLASMA and WATERJET are treated as "2.5-D sheet-cutting" machines: they
 * work on flat stock and produce a pierce + profile cut or an etch pass.
 * MILL and ROUTER are full 3-axis (and beyond) machines that can perform pocketing
 * and 3-D contouring as well as profiling.
 * LATHE is a 2-axis turning machine.
 */
enum class MachineType {
    LASER,
    PLASMA,
    WATERJET,
    MILL,
    ROUTER,
    LATHE
};

/// Return a human-readable name for a MachineType.
inline std::string machine_type_name(MachineType t) {
    switch (t) {
        case MachineType::LASER:    return "Laser";
        case MachineType::PLASMA:   return "Plasma";
        case MachineType::WATERJET: return "Waterjet";
        case MachineType::MILL:     return "Mill";
        case MachineType::ROUTER:   return "Router";
        case MachineType::LATHE:    return "Lathe";
    }
    return "Unknown";
}

/// Serialise a MachineType to a short ASCII token stored in SVG.
inline std::string machine_type_id(MachineType t) {
    switch (t) {
        case MachineType::LASER:    return "laser";
        case MachineType::PLASMA:   return "plasma";
        case MachineType::WATERJET: return "waterjet";
        case MachineType::MILL:     return "mill";
        case MachineType::ROUTER:   return "router";
        case MachineType::LATHE:    return "lathe";
    }
    return "laser";
}

/// Parse an ASCII token back to a MachineType (falls back to LASER).
inline MachineType machine_type_from_id(const std::string &id) {
    if (id == "plasma")   return MachineType::PLASMA;
    if (id == "waterjet") return MachineType::WATERJET;
    if (id == "mill")     return MachineType::MILL;
    if (id == "router")   return MachineType::ROUTER;
    if (id == "lathe")    return MachineType::LATHE;
    return MachineType::LASER;
}

// ---------------------------------------------------------------------------
// Tool types
// ---------------------------------------------------------------------------

/**
 * The physical form of a cutting tool.
 *
 * 2.5-D sheet machines use KERF_CUTTER (the "tool" is really a description
 * of the cutting beam/jet).  Milling tools carry more geometry.
 */
enum class ToolType {
    KERF_CUTTER,   ///< Laser beam / plasma arc / waterjet – described by kerf width
    END_MILL,      ///< Flat-bottomed end mill
    BALL_MILL,     ///< Ball-nose end mill
    V_BIT,         ///< V-shaped engraving bit
    DRILL_BIT,     ///< Twist drill
    TURNING_INSERT ///< Lathe turning insert
};

inline std::string tool_type_name(ToolType t) {
    switch (t) {
        case ToolType::KERF_CUTTER:    return "Kerf Cutter";
        case ToolType::END_MILL:       return "End Mill";
        case ToolType::BALL_MILL:      return "Ball Mill";
        case ToolType::V_BIT:          return "V-Bit";
        case ToolType::DRILL_BIT:      return "Drill Bit";
        case ToolType::TURNING_INSERT: return "Turning Insert";
    }
    return "Unknown";
}

inline std::string tool_type_id(ToolType t) {
    switch (t) {
        case ToolType::KERF_CUTTER:    return "kerf_cutter";
        case ToolType::END_MILL:       return "end_mill";
        case ToolType::BALL_MILL:      return "ball_mill";
        case ToolType::V_BIT:          return "v_bit";
        case ToolType::DRILL_BIT:      return "drill_bit";
        case ToolType::TURNING_INSERT: return "turning_insert";
    }
    return "kerf_cutter";
}

inline ToolType tool_type_from_id(const std::string &id) {
    if (id == "end_mill")       return ToolType::END_MILL;
    if (id == "ball_mill")      return ToolType::BALL_MILL;
    if (id == "v_bit")          return ToolType::V_BIT;
    if (id == "drill_bit")      return ToolType::DRILL_BIT;
    if (id == "turning_insert") return ToolType::TURNING_INSERT;
    return ToolType::KERF_CUTTER;
}

// ---------------------------------------------------------------------------
// Operation types
// ---------------------------------------------------------------------------

/**
 * The type of machining operation applied to a path or shape.
 */
enum class OperationType {
    // Applicable to all machine types
    PROFILE,  ///< Cut along the outside (or inside) of a closed path
    // Sheet-cutting specific
    PIERCE,   ///< Punch a starting hole (plasma/waterjet)
    MARK,     ///< Low-power etch / scribe without full cut-through
    // Milling specific
    POCKET,   ///< Clear material inside a closed boundary
    DRILL,    ///< Drill a hole at the centre of each selected circle/point
    CONTOUR   ///< 3-D surface contouring along an open path
};

inline std::string operation_type_name(OperationType t) {
    switch (t) {
        case OperationType::PROFILE: return "Profile";
        case OperationType::PIERCE:  return "Pierce";
        case OperationType::MARK:    return "Mark";
        case OperationType::POCKET:  return "Pocket";
        case OperationType::DRILL:   return "Drill";
        case OperationType::CONTOUR: return "Contour";
    }
    return "Profile";
}

inline std::string operation_type_id(OperationType t) {
    switch (t) {
        case OperationType::PROFILE: return "profile";
        case OperationType::PIERCE:  return "pierce";
        case OperationType::MARK:    return "mark";
        case OperationType::POCKET:  return "pocket";
        case OperationType::DRILL:   return "drill";
        case OperationType::CONTOUR: return "contour";
    }
    return "profile";
}

inline OperationType operation_type_from_id(const std::string &id) {
    if (id == "pierce")  return OperationType::PIERCE;
    if (id == "mark")    return OperationType::MARK;
    if (id == "pocket")  return OperationType::POCKET;
    if (id == "drill")   return OperationType::DRILL;
    if (id == "contour") return OperationType::CONTOUR;
    return OperationType::PROFILE;
}

// ---------------------------------------------------------------------------
// Cut side (for profile operations)
// ---------------------------------------------------------------------------

enum class CutSide {
    ON,      ///< Tool centreline follows the path exactly
    INSIDE,  ///< Compensate tool radius inward (for pockets / inside cuts)
    OUTSIDE  ///< Compensate tool radius outward (for external profiles)
};

inline std::string cut_side_id(CutSide s) {
    switch (s) {
        case CutSide::ON:      return "on";
        case CutSide::INSIDE:  return "inside";
        case CutSide::OUTSIDE: return "outside";
    }
    return "on";
}

inline CutSide cut_side_from_id(const std::string &id) {
    if (id == "inside")  return CutSide::INSIDE;
    if (id == "outside") return CutSide::OUTSIDE;
    return CutSide::ON;
}

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_TYPES_H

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
