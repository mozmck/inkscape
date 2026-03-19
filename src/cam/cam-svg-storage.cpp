// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM data persistence – implementation
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#include "cam-svg-storage.h"

#include <cstring>
#include <memory>
#include <string>

#include "cam-job.h"
#include "cam-machine.h"
#include "cam-operation.h"
#include "cam-tool.h"
#include "cam-types.h"

#include "document.h"
#include "gc-anchored.h"
#include "object/sp-defs.h"
#include "xml/document.h"
#include "xml/node.h"
#include "xml/repr.h"

namespace Inkscape {
namespace CAM {

// ---------------------------------------------------------------------------
// Helpers: read/write attributes as strings
// ---------------------------------------------------------------------------

static std::string attr_str(Inkscape::XML::Node *node, const char *key,
                             const char *fallback = "")
{
    const char *v = node->attribute(key);
    return v ? v : fallback;
}

static double attr_double(Inkscape::XML::Node *node, const char *key,
                          double fallback = 0.0)
{
    const char *v = node->attribute(key);
    if (!v) return fallback;
    try { return std::stod(v); } catch (...) { return fallback; }
}

static int attr_int(Inkscape::XML::Node *node, const char *key, int fallback = 0)
{
    const char *v = node->attribute(key);
    if (!v) return fallback;
    try { return std::stoi(v); } catch (...) { return fallback; }
}

static bool attr_bool(Inkscape::XML::Node *node, const char *key, bool fallback = true)
{
    const char *v = node->attribute(key);
    if (!v) return fallback;
    return std::string(v) == "true" || std::string(v) == "1";
}

static void set_attr_double(Inkscape::XML::Node *node, const char *key, double v)
{
    node->setAttribute(key, std::to_string(v).c_str());
}

static void set_attr_int(Inkscape::XML::Node *node, const char *key, int v)
{
    node->setAttribute(key, std::to_string(v).c_str());
}

// ---------------------------------------------------------------------------
// Load: machine
// ---------------------------------------------------------------------------

static CamMachine load_machine(Inkscape::XML::Node *node)
{
    CamMachine m;
    m.name           = attr_str(node, "name", "My Machine");
    m.type           = machine_type_from_id(attr_str(node, "type", "laser"));
    m.bed_width      = attr_double(node, "bed-width",  1000.0);
    m.bed_height     = attr_double(node, "bed-height", 1000.0);
    m.bed_depth      = attr_double(node, "bed-depth",  0.0);
    m.max_feed_rate  = attr_double(node, "max-feed-rate",   10000.0);
    m.max_plunge_rate= attr_double(node, "max-plunge-rate", 1000.0);
    m.safe_z         = attr_double(node, "safe-z",     5.0);
    m.post_processor = attr_str(node, "post-processor", "grbl");
    m.preamble       = attr_str(node, "preamble",  "");
    m.postamble      = attr_str(node, "postamble", "");
    return m;
}

// ---------------------------------------------------------------------------
// Load: tool
// ---------------------------------------------------------------------------

static CamTool load_tool(Inkscape::XML::Node *node)
{
    CamTool t;
    t.id            = attr_str(node, "id",   "T1");
    t.name          = attr_str(node, "name", "Unnamed Tool");
    t.type          = tool_type_from_id(attr_str(node, "type", "kerf_cutter"));
    t.diameter      = attr_double(node, "diameter",     0.0);
    t.flute_length  = attr_double(node, "flute-length", 0.0);
    t.shank_diameter= attr_double(node, "shank-diameter", 0.0);
    t.feed_rate     = attr_double(node, "feed-rate",    1000.0);
    t.plunge_rate   = attr_double(node, "plunge-rate",  300.0);
    t.spindle_speed = attr_double(node, "spindle-speed",0.0);
    t.power_percent = attr_double(node, "power-percent",100.0);
    t.pierce_delay  = attr_double(node, "pierce-delay", 0.0);
    t.cut_depth     = attr_double(node, "cut-depth",    0.0);
    t.pass_depth    = attr_double(node, "pass-depth",   0.0);
    return t;
}

// ---------------------------------------------------------------------------
// Load: operation
// ---------------------------------------------------------------------------

static CamOperation load_operation(Inkscape::XML::Node *node)
{
    CamOperation op;
    op.id              = attr_str(node, "id",   "op1");
    op.name            = attr_str(node, "name", "Unnamed Operation");
    op.type            = operation_type_from_id(attr_str(node, "type", "profile"));
    op.tool_id         = attr_str(node, "tool-id", "");
    op.cut_side        = cut_side_from_id(attr_str(node, "cut-side", "on"));
    op.depth           = attr_double(node, "depth",          0.0);
    op.floor_stock     = attr_double(node, "floor-stock",    0.0);
    op.bridge_width    = attr_double(node, "bridge-width",   0.0);
    op.bridge_count    = attr_int(   node, "bridge-count",   0);
    op.feed_rate_override = attr_double(node, "feed-rate-override", 0.0);
    op.power_override  = attr_double(node, "power-override", 0.0);
    op.lead_radius     = attr_double(node, "lead-radius",    0.0);
    op.enabled         = attr_bool(  node, "enabled",        true);
    op.order           = attr_int(   node, "order",          0);

    // Child <inkscape:cam-path ref="..."/> elements
    for (auto *child = node->firstChild(); child; child = child->next()) {
        if (child->name() && std::strcmp(child->name(), CamNs::PATH_REF) == 0) {
            const char *ref = child->attribute("ref");
            if (ref) op.path_ids.push_back(ref);
        }
    }
    return op;
}

// ---------------------------------------------------------------------------
// Public: load
// ---------------------------------------------------------------------------

std::unique_ptr<CamJob> cam_job_load(SPDocument *document)
{
    auto job = std::make_unique<CamJob>();
    if (!document) return job;

    SPDefs *defs = document->getDefs();
    if (!defs) return job;

    Inkscape::XML::Node *defs_repr = defs->getRepr();
    if (!defs_repr) return job;

    // Search for the <inkscape:cam-job> element
    Inkscape::XML::Node *job_node = nullptr;
    for (auto *child = defs_repr->firstChild(); child; child = child->next()) {
        if (child->name() && std::strcmp(child->name(), CamNs::JOB) == 0) {
            job_node = child;
            break;
        }
    }
    if (!job_node) return job; // No CAM data yet → return empty job

    job->name = attr_str(job_node, "name", "Untitled Job");

    for (auto *child = job_node->firstChild(); child; child = child->next()) {
        if (!child->name()) continue;

        if (std::strcmp(child->name(), CamNs::MACHINE) == 0) {
            job->machine = load_machine(child);
        } else if (std::strcmp(child->name(), CamNs::TOOL) == 0) {
            job->tools.push_back(load_tool(child));
        } else if (std::strcmp(child->name(), CamNs::OPERATION) == 0) {
            job->operations.push_back(load_operation(child));
        }
    }
    job->sort_operations();
    return job;
}

// ---------------------------------------------------------------------------
// Save helpers
// ---------------------------------------------------------------------------

static void save_machine(Inkscape::XML::Document *xml_doc,
                         Inkscape::XML::Node *parent,
                         const CamMachine &m)
{
    auto *node = xml_doc->createElement(CamNs::MACHINE);
    node->setAttribute("name",            m.name.c_str());
    node->setAttribute("type",            machine_type_id(m.type).c_str());
    set_attr_double(node, "bed-width",    m.bed_width);
    set_attr_double(node, "bed-height",   m.bed_height);
    set_attr_double(node, "bed-depth",    m.bed_depth);
    set_attr_double(node, "max-feed-rate",   m.max_feed_rate);
    set_attr_double(node, "max-plunge-rate", m.max_plunge_rate);
    set_attr_double(node, "safe-z",       m.safe_z);
    node->setAttribute("post-processor", m.post_processor.c_str());
    if (!m.preamble.empty())  node->setAttribute("preamble",  m.preamble.c_str());
    if (!m.postamble.empty()) node->setAttribute("postamble", m.postamble.c_str());
    parent->appendChild(node);
    Inkscape::GC::release(node);
}

static void save_tool(Inkscape::XML::Document *xml_doc,
                      Inkscape::XML::Node *parent,
                      const CamTool &t)
{
    auto *node = xml_doc->createElement(CamNs::TOOL);
    node->setAttribute("id",   t.id.c_str());
    node->setAttribute("name", t.name.c_str());
    node->setAttribute("type", tool_type_id(t.type).c_str());
    set_attr_double(node, "diameter",       t.diameter);
    set_attr_double(node, "flute-length",   t.flute_length);
    set_attr_double(node, "shank-diameter", t.shank_diameter);
    set_attr_double(node, "feed-rate",      t.feed_rate);
    set_attr_double(node, "plunge-rate",    t.plunge_rate);
    set_attr_double(node, "spindle-speed",  t.spindle_speed);
    set_attr_double(node, "power-percent",  t.power_percent);
    set_attr_double(node, "pierce-delay",   t.pierce_delay);
    set_attr_double(node, "cut-depth",      t.cut_depth);
    set_attr_double(node, "pass-depth",     t.pass_depth);
    parent->appendChild(node);
    Inkscape::GC::release(node);
}

static void save_operation(Inkscape::XML::Document *xml_doc,
                           Inkscape::XML::Node *parent,
                           const CamOperation &op)
{
    auto *node = xml_doc->createElement(CamNs::OPERATION);
    node->setAttribute("id",      op.id.c_str());
    node->setAttribute("name",    op.name.c_str());
    node->setAttribute("type",    operation_type_id(op.type).c_str());
    node->setAttribute("tool-id", op.tool_id.c_str());
    node->setAttribute("cut-side",cut_side_id(op.cut_side).c_str());
    set_attr_double(node, "depth",          op.depth);
    set_attr_double(node, "floor-stock",    op.floor_stock);
    set_attr_double(node, "bridge-width",   op.bridge_width);
    set_attr_int(   node, "bridge-count",   op.bridge_count);
    set_attr_double(node, "feed-rate-override", op.feed_rate_override);
    set_attr_double(node, "power-override", op.power_override);
    set_attr_double(node, "lead-radius",    op.lead_radius);
    node->setAttribute("enabled", op.enabled ? "true" : "false");
    set_attr_int(   node, "order",          op.order);

    // Child path-refs
    for (const auto &pid : op.path_ids) {
        auto *pref = xml_doc->createElement(CamNs::PATH_REF);
        pref->setAttribute("ref", pid.c_str());
        node->appendChild(pref);
        Inkscape::GC::release(pref);
    }

    parent->appendChild(node);
    Inkscape::GC::release(node);
}

// ---------------------------------------------------------------------------
// Public: save
// ---------------------------------------------------------------------------

void cam_job_save(const CamJob &job, SPDocument *document)
{
    if (!document) return;

    SPDefs *defs = document->getDefs();
    if (!defs) return;

    Inkscape::XML::Node    *defs_repr = defs->getRepr();
    Inkscape::XML::Document *xml_doc  = defs_repr->document();
    if (!defs_repr || !xml_doc) return;

    // Remove any existing cam-job node
    for (auto *child = defs_repr->firstChild(); child; child = child->next()) {
        if (child->name() && std::strcmp(child->name(), CamNs::JOB) == 0) {
            defs_repr->removeChild(child);
            break;
        }
    }

    // Create a fresh <inkscape:cam-job> node
    auto *job_node = xml_doc->createElement(CamNs::JOB);
    job_node->setAttribute("name", job.name.c_str());

    save_machine(xml_doc, job_node, job.machine);

    for (const auto &t : job.tools) {
        save_tool(xml_doc, job_node, t);
    }
    for (const auto &op : job.operations) {
        save_operation(xml_doc, job_node, op);
    }

    defs_repr->appendChild(job_node);
    Inkscape::GC::release(job_node);
}

} // namespace CAM
} // namespace Inkscape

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
