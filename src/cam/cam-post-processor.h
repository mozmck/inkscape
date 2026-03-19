// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM post-processor interface
 *
 * A post-processor converts an abstract toolpath description into
 * machine-specific G-code (or equivalent command language).
 *
 * Post-processors are Python scripts placed in the `share/cam/post/` directory.
 * Each script must expose:
 *
 *   @code
 *   # Required metadata
 *   POST_NAME    = "GRBL"          # human-readable name
 *   POST_DESCRIPTION = "..."       # brief description
 *   POST_EXT     = ".nc"           # default output file extension
 *
 *   def begin_job(machine):   ...  # called once at start
 *   def begin_tool(tool):     ...  # called on every tool change
 *   def move_rapid(x, y, z):  ...  # rapid positioning
 *   def move_feed(x, y, z):   ...  # linear cut move
 *   def arc_cw(x, y, z, i, j, k): ...  # CW arc
 *   def arc_ccw(x, y, z, i, j, k): ...
 *   def end_job():            ...  # called once at end
 *   @endcode
 *
 * Scripts receive machine/tool dicts with the same keys as the SVG attributes.
 *
 * The C++ post-processor runner calls these functions via the Python C API
 * (already available via Inkscape's extension infrastructure).
 * Future work: add Lua or JavaScript backends as alternatives.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_POST_PROCESSOR_H
#define SEEN_INKSCAPE_CAM_POST_PROCESSOR_H

#include <string>
#include <vector>

namespace Inkscape {
namespace CAM {

struct CamJob;

/**
 * Metadata describing a post-processor script.
 */
struct PostProcessorInfo {
    std::string id;           ///< Stem of the script filename (e.g. "grbl")
    std::string name;         ///< Human-readable name (e.g. "GRBL 1.1")
    std::string description;  ///< Brief description
    std::string extension;    ///< Default output file extension (e.g. ".nc")
    std::string script_path;  ///< Absolute path to the Python script
};

/**
 * Scan `share/cam/post/` and return available post-processor scripts.
 *
 * The search path is `<inkscape_data_dir>/cam/post/`.
 */
std::vector<PostProcessorInfo> cam_list_post_processors();

/**
 * Run the post-processor identified by @p post_id on @p job and return the
 * resulting G-code (or equivalent output) as a string.
 *
 * Returns an error message prefixed with "ERROR:" if the script cannot be
 * found or raises an exception.
 *
 * @param post_id   Stem of the post-processor script filename (e.g. "grbl").
 * @param job       The CAM job to process.
 * @param output    Filled with the generated code on success.
 * @return          true on success, false on error.
 */
bool cam_run_post_processor(const std::string &post_id,
                            const CamJob      &job,
                            std::string       &output);

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_POST_PROCESSOR_H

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
