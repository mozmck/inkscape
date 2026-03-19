// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM post-processor – implementation
 *
 * Currently uses Python (via process invocation) to run the post-processor
 * scripts.  Each script is called with a JSON-encoded job description on
 * stdin and is expected to print G-code (or equivalent) to stdout.
 *
 * Script discovery scans `<inkscape_datadir>/cam/post/*.py`.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#include "cam-post-processor.h"

#include <glib.h>
#include <glib/gstdio.h>

#include <glibmm/fileutils.h>
#include <glibmm/miscutils.h>
#include <glibmm/spawn.h>
#include <glibmm/ustring.h>

#include "cam-job.h"
#include "cam-machine.h"
#include "cam-operation.h"
#include "cam-tool.h"
#include "cam-types.h"
#include "path-prefix.h"

namespace Inkscape {
namespace CAM {

// ---------------------------------------------------------------------------
// Minimal JSON-like serialisation (avoids pulling in a full JSON library)
// ---------------------------------------------------------------------------

static std::string json_escape(const std::string &s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;      break;
        }
    }
    return out;
}

static std::string quote(const std::string &s) { return "\"" + json_escape(s) + "\""; }

static std::string job_to_json(const CamJob &job)
{
    std::string j;
    j += "{\n";
    j += "  \"name\": " + quote(job.name) + ",\n";

    // Machine
    const auto &m = job.machine;
    j += "  \"machine\": {\n";
    j += "    \"name\": " + quote(m.name) + ",\n";
    j += "    \"type\": " + quote(machine_type_id(m.type)) + ",\n";
    j += "    \"bed_width\": "       + std::to_string(m.bed_width)      + ",\n";
    j += "    \"bed_height\": "      + std::to_string(m.bed_height)     + ",\n";
    j += "    \"bed_depth\": "       + std::to_string(m.bed_depth)      + ",\n";
    j += "    \"max_feed_rate\": "   + std::to_string(m.max_feed_rate)  + ",\n";
    j += "    \"max_plunge_rate\": " + std::to_string(m.max_plunge_rate)+ ",\n";
    j += "    \"safe_z\": "          + std::to_string(m.safe_z)         + ",\n";
    j += "    \"post_processor\": "  + quote(m.post_processor)          + ",\n";
    j += "    \"preamble\": "        + quote(m.preamble)                + ",\n";
    j += "    \"postamble\": "       + quote(m.postamble)               + "\n";
    j += "  },\n";

    // Tools
    j += "  \"tools\": [\n";
    for (std::size_t i = 0; i < job.tools.size(); ++i) {
        const auto &t = job.tools[i];
        j += "    {\n";
        j += "      \"id\": "             + quote(t.id)                          + ",\n";
        j += "      \"name\": "           + quote(t.name)                        + ",\n";
        j += "      \"type\": "           + quote(tool_type_id(t.type))          + ",\n";
        j += "      \"diameter\": "       + std::to_string(t.diameter)           + ",\n";
        j += "      \"feed_rate\": "      + std::to_string(t.feed_rate)          + ",\n";
        j += "      \"plunge_rate\": "    + std::to_string(t.plunge_rate)        + ",\n";
        j += "      \"spindle_speed\": "  + std::to_string(t.spindle_speed)      + ",\n";
        j += "      \"power_percent\": "  + std::to_string(t.power_percent)      + ",\n";
        j += "      \"pierce_delay\": "   + std::to_string(t.pierce_delay)       + ",\n";
        j += "      \"cut_depth\": "      + std::to_string(t.cut_depth)          + ",\n";
        j += "      \"pass_depth\": "     + std::to_string(t.pass_depth)         + "\n";
        j += "    }";
        if (i + 1 < job.tools.size()) j += ",";
        j += "\n";
    }
    j += "  ],\n";

    // Operations
    j += "  \"operations\": [\n";
    for (std::size_t i = 0; i < job.operations.size(); ++i) {
        const auto &op = job.operations[i];
        j += "    {\n";
        j += "      \"id\": "               + quote(op.id)                              + ",\n";
        j += "      \"name\": "             + quote(op.name)                            + ",\n";
        j += "      \"type\": "             + quote(operation_type_id(op.type))         + ",\n";
        j += "      \"tool_id\": "          + quote(op.tool_id)                         + ",\n";
        j += "      \"cut_side\": "         + quote(cut_side_id(op.cut_side))           + ",\n";
        j += "      \"depth\": "            + std::to_string(op.depth)                  + ",\n";
        j += "      \"floor_stock\": "      + std::to_string(op.floor_stock)            + ",\n";
        j += "      \"bridge_width\": "     + std::to_string(op.bridge_width)           + ",\n";
        j += "      \"bridge_count\": "     + std::to_string(op.bridge_count)           + ",\n";
        j += "      \"feed_rate_override\": "+ std::to_string(op.feed_rate_override)    + ",\n";
        j += "      \"power_override\": "   + std::to_string(op.power_override)         + ",\n";
        j += "      \"lead_radius\": "      + std::to_string(op.lead_radius)            + ",\n";
        j += "      \"enabled\": "          + (op.enabled ? "true" : "false")           + ",\n";
        j += "      \"order\": "            + std::to_string(op.order)                  + ",\n";
        j += "      \"path_ids\": [";
        for (std::size_t p = 0; p < op.path_ids.size(); ++p) {
            j += quote(op.path_ids[p]);
            if (p + 1 < op.path_ids.size()) j += ", ";
        }
        j += "]\n";
        j += "    }";
        if (i + 1 < job.operations.size()) j += ",";
        j += "\n";
    }
    j += "  ]\n";
    j += "}\n";
    return j;
}

// ---------------------------------------------------------------------------
// Script discovery
// ---------------------------------------------------------------------------

static std::string post_scripts_dir()
{
    return Glib::build_filename(get_inkscape_datadir(), "cam", "post");
}

std::vector<PostProcessorInfo> cam_list_post_processors()
{
    std::vector<PostProcessorInfo> result;

    std::string dir = post_scripts_dir();
    if (!Glib::file_test(dir, Glib::FILE_TEST_IS_DIR)) {
        return result;
    }

    Glib::Dir gdir(dir);
    for (const std::string &fname : gdir) {
        if (!Glib::str_has_suffix(fname, ".py")) continue;

        PostProcessorInfo info;
        info.script_path = Glib::build_filename(dir, fname);
        info.id = fname.substr(0, fname.size() - 3); // strip .py
        info.name = info.id;      // default; script may override via metadata
        info.extension = ".nc";

        // Quick scan for POST_NAME / POST_EXT / POST_DESCRIPTION at the top of the file
        try {
            std::string content = Glib::file_get_contents(info.script_path);
            auto extract = [&](const std::string &key, std::string &dest) {
                auto pos = content.find(key + " = \"");
                if (pos == std::string::npos) return;
                pos += key.size() + 4;
                auto end = content.find('"', pos);
                if (end == std::string::npos) return;
                dest = content.substr(pos, end - pos);
            };
            extract("POST_NAME",        info.name);
            extract("POST_EXT",         info.extension);
            extract("POST_DESCRIPTION", info.description);
        } catch (...) {}

        result.push_back(std::move(info));
    }

    return result;
}

// ---------------------------------------------------------------------------
// Post-processor runner
// ---------------------------------------------------------------------------

bool cam_run_post_processor(const std::string &post_id,
                            const CamJob      &job,
                            std::string       &output)
{
    // Locate the script
    std::string script = Glib::build_filename(post_scripts_dir(), post_id + ".py");
    if (!Glib::file_test(script, Glib::FILE_TEST_EXISTS)) {
        output = "ERROR: Post-processor script not found: " + script;
        return false;
    }

    // Write the job description to a temporary file
    std::string json_input = job_to_json(job);
    std::string tmp_path;
    {
        gchar *tmp_name = nullptr;
        gint   tmp_fd   = g_file_open_tmp("inkscape-cam-XXXXXX.json", &tmp_name, nullptr);
        if (tmp_fd < 0 || !tmp_name) {
            output = "ERROR: Could not create temporary file for post-processor input";
            return false;
        }
        tmp_path = tmp_name;
        g_free(tmp_name);
        g_close(tmp_fd, nullptr);  // portable close via GLib
    }

    // Write JSON to the temp file
    try {
        Glib::file_set_contents(tmp_path, json_input);
    } catch (Glib::FileError const &e) {
        g_remove(tmp_path.c_str());
        output = std::string("ERROR: Could not write temporary file: ") + e.what();
        return false;
    }

    // Invoke: python3 <script> <tmp_json_path>
    std::vector<std::string> argv = {"python3", script, tmp_path};

    int exit_status = 0;
    std::string stdout_data, stderr_data;

    auto on_success = [&]() -> bool {
        try {
            Glib::spawn_sync(
                "",          // working directory (inherit)
                argv,
                Glib::SpawnFlags::SPAWN_SEARCH_PATH,
                {},          // child setup slot
                &stdout_data,
                &stderr_data,
                &exit_status
            );
        } catch (Glib::SpawnError const &e) {
            output = std::string("ERROR: Failed to run post-processor: ") + e.what();
            return false;
        }
        return true;
    };

    bool spawn_ok = on_success();
    g_remove(tmp_path.c_str());  // always clean up

    if (!spawn_ok) return false;

    if (exit_status != 0) {
        output = "ERROR: Post-processor exited with status "
               + std::to_string(exit_status) + ":\n" + stderr_data;
        return false;
    }

    output = stdout_data;
    return true;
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
