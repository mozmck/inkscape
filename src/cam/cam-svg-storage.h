// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM data persistence – read/write CAM job data to/from the SVG document
 *
 * CAM data is stored in the SVG <defs> section using a dedicated XML namespace
 * (SP_CAM_NS_URI).  Standard SVG viewers simply ignore elements they do not
 * understand, so the SVG file remains valid and renderable.
 *
 * Layout inside <svg:defs>:
 * @code
 *   <inkscape:cam-job name="Untitled Job">
 *     <inkscape:cam-machine name="My Machine" type="laser" .../>
 *     <inkscape:cam-tool    id="T1" name="..." type="kerf_cutter" .../>
 *     <inkscape:cam-operation id="op1" name="..." type="profile" tool="T1" ...>
 *       <inkscape:cam-path ref="svgElemId"/>
 *       ...
 *     </inkscape:cam-operation>
 *     ...
 *   </inkscape:cam-job>
 * @endcode
 *
 * All element names are prefixed with the `inkscape` namespace prefix to stay
 * consistent with other Inkscape extensions to SVG.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_CAM_SVG_STORAGE_H
#define SEEN_INKSCAPE_CAM_SVG_STORAGE_H

#include <memory>

class SPDocument;

namespace Inkscape {
namespace CAM {

struct CamJob;

/// XML element / attribute names used in the SVG
namespace CamNs {
    /// Element tag for the entire job
    inline constexpr char const *JOB         = "inkscape:cam-job";
    /// Element tag for the machine description
    inline constexpr char const *MACHINE     = "inkscape:cam-machine";
    /// Element tag for a tool entry
    inline constexpr char const *TOOL        = "inkscape:cam-tool";
    /// Element tag for an operation
    inline constexpr char const *OPERATION   = "inkscape:cam-operation";
    /// Element tag for an SVG-path reference inside an operation
    inline constexpr char const *PATH_REF    = "inkscape:cam-path";
} // namespace CamNs

/**
 * Load the CamJob stored in @p document, or create a new empty one.
 *
 * @param document  The Inkscape SVG document to read from.
 * @return          A heap-allocated CamJob (never nullptr).
 */
std::unique_ptr<CamJob> cam_job_load(SPDocument *document);

/**
 * Save @p job into @p document's defs, replacing any existing job data.
 *
 * The document is *not* automatically marked as modified by this call;
 * callers should call document->setModifiedSinceSave() if required.
 *
 * @param job       The job to serialise.
 * @param document  Target Inkscape SVG document.
 */
void cam_job_save(const CamJob &job, SPDocument *document);

} // namespace CAM
} // namespace Inkscape

#endif // SEEN_INKSCAPE_CAM_SVG_STORAGE_H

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
