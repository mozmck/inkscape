// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM dock panel – implementation
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#include "cam-panel.h"

#include <algorithm>
#include <iostream>

#include <sigc++/functors/mem_fun.h>
#include <glibmm/fileutils.h>
#include <glibmm/i18n.h>
#include <glibmm/ustring.h>
#include <gtkmm/adjustment.h>
#include <gtkmm/filechooserdialog.h>
#include <gtkmm/grid.h>
#include <gtkmm/label.h>
#include <gtkmm/messagedialog.h>
#include <gtkmm/scrolledwindow.h>
#include <gtkmm/separator.h>
#include <gtkmm/textbuffer.h>

#include "cam/cam-job.h"
#include "cam/cam-machine.h"
#include "cam/cam-operation.h"
#include "cam/cam-post-processor.h"
#include "cam/cam-svg-storage.h"
#include "cam/cam-tool.h"
#include "cam/cam-types.h"

#include "desktop.h"
#include "document.h"
#include "document-undo.h"
#include "selection.h"

#include "ui/pack.h"

namespace Inkscape {
namespace UI {
namespace Dialog {

// ============================================================================
// Construction
// ============================================================================

CamPanel::CamPanel()
    : DialogBase("/dialogs/cam", "CAMPanel")
    , _job(std::make_unique<CAM::CamJob>())
    , _tool_add_btn(_("Add Tool"))
    , _tool_remove_btn(_("Remove"))
    , _op_add_btn(_("Add Operation"))
    , _op_remove_btn(_("Remove"))
    , _op_assign_btn(_("Assign Selected Paths"))
    , _generate_btn(_("Generate G-code"))
    , _save_btn(_("Save G-code…"))
{
    get_style_context()->add_class("cam-panel");

    _setup_job_tab();
    _setup_tools_tab();
    _setup_ops_tab();
    _setup_output_tab();

    _notebook.append_page(_page_job,    _("Job / Machine"));
    _notebook.append_page(_page_tools,  _("Tools"));
    _notebook.append_page(_page_ops,    _("Operations"));
    _notebook.append_page(_page_output, _("Output"));

    _notebook.set_scrollable(true);
    UI::pack_start(*this, _notebook);

    show_all_children();
}

CamPanel::~CamPanel() = default;

// ============================================================================
// Document / desktop lifecycle
// ============================================================================

void CamPanel::documentReplaced()
{
    _load_job();
    _populate_job_tab();
    _populate_tools_tab();
    _populate_ops_tab();
}

void CamPanel::desktopReplaced()
{
    documentReplaced();
}

// ============================================================================
// Job persistence
// ============================================================================

void CamPanel::_load_job()
{
    if (auto *doc = getDocument()) {
        _job = CAM::cam_job_load(doc);
    } else {
        _job = std::make_unique<CAM::CamJob>();
    }
}

void CamPanel::_save_job()
{
    if (auto *doc = getDocument()) {
        CAM::cam_job_save(*_job, doc);
        DocumentUndo::done(doc, _("Save CAM job"), "");
    }
}

// ============================================================================
// Tab 1: Job / Machine
// ============================================================================

static Gtk::Label *make_label(const Glib::ustring &text)
{
    auto *label = Gtk::make_managed<Gtk::Label>(text);
    label->set_halign(Gtk::ALIGN_END);
    label->set_margin_end(6);
    return label;
}

void CamPanel::_setup_job_tab()
{
    auto *grid = Gtk::make_managed<Gtk::Grid>();
    grid->set_row_spacing(4);
    grid->set_column_spacing(4);
    grid->set_margin_start(8);
    grid->set_margin_end(8);
    grid->set_margin_top(8);
    grid->set_margin_bottom(8);

    int row = 0;

    // Job name
    grid->attach(*make_label(_("Job name:")), 0, row, 1, 1);
    _job_name_entry.set_hexpand(true);
    grid->attach(_job_name_entry, 1, row++, 1, 1);

    // Separator
    auto *sep1 = Gtk::make_managed<Gtk::Separator>(Gtk::ORIENTATION_HORIZONTAL);
    sep1->set_margin_top(4);
    sep1->set_margin_bottom(4);
    grid->attach(*sep1, 0, row++, 2, 1);

    // Machine name
    grid->attach(*make_label(_("Machine name:")), 0, row, 1, 1);
    _machine_name_entry.set_hexpand(true);
    grid->attach(_machine_name_entry, 1, row++, 1, 1);

    // Machine type
    grid->attach(*make_label(_("Machine type:")), 0, row, 1, 1);
    for (auto *label : {_("Laser"), _("Plasma"), _("Waterjet"), _("Mill"), _("Router"), _("Lathe")}) {
        _machine_type_combo.append(label);
    }
    _machine_type_combo.set_active(0);
    grid->attach(_machine_type_combo, 1, row++, 1, 1);

    // Bed width/height/depth
    auto make_spin = [](double min, double max, double step, double page) {
        auto *adj = Gtk::Adjustment::create(0.0, min, max, step, page);
        auto *spin = Gtk::make_managed<Gtk::SpinButton>(adj, step, 1);
        spin->set_hexpand(true);
        return spin;
    };

    grid->attach(*make_label(_("Bed width (mm):")), 0, row, 1, 1);
    _bed_width_spin  = make_spin(1.0, 100000.0, 1.0, 10.0);
    grid->attach(*_bed_width_spin, 1, row++, 1, 1);

    grid->attach(*make_label(_("Bed height (mm):")), 0, row, 1, 1);
    _bed_height_spin = make_spin(1.0, 100000.0, 1.0, 10.0);
    grid->attach(*_bed_height_spin, 1, row++, 1, 1);

    grid->attach(*make_label(_("Bed depth (mm):")), 0, row, 1, 1);
    _bed_depth_spin  = make_spin(0.0, 100000.0, 1.0, 10.0);
    _bed_depth_spin->set_tooltip_text(_("Z travel for mill/router; leave 0 for sheet-cutting machines"));
    grid->attach(*_bed_depth_spin, 1, row++, 1, 1);

    grid->attach(*make_label(_("Safe Z (mm):")), 0, row, 1, 1);
    _safe_z_spin = make_spin(0.1, 1000.0, 0.5, 5.0);
    _safe_z_spin->set_tooltip_text(_("Height to retract to when rapids are safe"));
    grid->attach(*_safe_z_spin, 1, row++, 1, 1);

    grid->attach(*make_label(_("Max feed (mm/min):")), 0, row, 1, 1);
    _max_feed_spin = make_spin(1.0, 1000000.0, 100.0, 1000.0);
    grid->attach(*_max_feed_spin, 1, row++, 1, 1);

    // Post-processor
    auto *sep2 = Gtk::make_managed<Gtk::Separator>(Gtk::ORIENTATION_HORIZONTAL);
    sep2->set_margin_top(4);
    sep2->set_margin_bottom(4);
    grid->attach(*sep2, 0, row++, 2, 1);

    grid->attach(*make_label(_("Post-processor:")), 0, row, 1, 1);
    grid->attach(_post_combo, 1, row++, 1, 1);
    _refresh_post_list();

    // Save button
    auto *save_btn = Gtk::make_managed<Gtk::Button>(_("Save Job Settings"));
    save_btn->signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_job_tab_changed));
    save_btn->set_margin_top(8);
    grid->attach(*save_btn, 0, row++, 2, 1);

    auto *scroll = Gtk::make_managed<Gtk::ScrolledWindow>();
    scroll->set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    scroll->add(*grid);
    scroll->set_vexpand(true);
    UI::pack_start(_page_job, *scroll);
}

void CamPanel::_populate_job_tab()
{
    if (!_job) return;

    _job_name_entry.set_text(_job->name);
    _machine_name_entry.set_text(_job->machine.name);

    int type_idx = static_cast<int>(_job->machine.type);
    _machine_type_combo.set_active(type_idx);

    if (_bed_width_spin)  _bed_width_spin->set_value(_job->machine.bed_width);
    if (_bed_height_spin) _bed_height_spin->set_value(_job->machine.bed_height);
    if (_bed_depth_spin)  _bed_depth_spin->set_value(_job->machine.bed_depth);
    if (_safe_z_spin)     _safe_z_spin->set_value(_job->machine.safe_z);
    if (_max_feed_spin)   _max_feed_spin->set_value(_job->machine.max_feed_rate);

    // Select the matching post-processor
    _post_combo.set_active_text(_job->machine.post_processor);
}

void CamPanel::_on_job_tab_changed()
{
    if (!_job) return;

    _job->name                    = _job_name_entry.get_text();
    _job->machine.name            = _machine_name_entry.get_text();
    _job->machine.type            = static_cast<CAM::MachineType>(_machine_type_combo.get_active_row_number());
    if (_bed_width_spin)  _job->machine.bed_width     = _bed_width_spin->get_value();
    if (_bed_height_spin) _job->machine.bed_height    = _bed_height_spin->get_value();
    if (_bed_depth_spin)  _job->machine.bed_depth     = _bed_depth_spin->get_value();
    if (_safe_z_spin)     _job->machine.safe_z        = _safe_z_spin->get_value();
    if (_max_feed_spin)   _job->machine.max_feed_rate = _max_feed_spin->get_value();
    _job->machine.post_processor  = _post_combo.get_active_text();

    _save_job();
}

void CamPanel::_refresh_post_list()
{
    _post_combo.remove_all();
    auto posts = CAM::cam_list_post_processors();
    for (const auto &p : posts) {
        _post_combo.append(p.id, p.name);
    }
    if (_post_combo.get_model()->children().empty()) {
        // Fallback entries when scripts are not installed yet
        _post_combo.append("grbl",     "GRBL 1.1");
        _post_combo.append("linuxcnc", "LinuxCNC");
        _post_combo.append("plasma",   "Plasma / SheetCAM");
    }
    _post_combo.set_active(0);
}

// ============================================================================
// Tab 2: Tools
// ============================================================================

void CamPanel::_setup_tools_tab()
{
    // List store and view
    _tool_store = Gtk::ListStore::create(_tool_cols);
    _tool_view.set_model(_tool_store);
    _tool_view.set_vexpand(true);

    _tool_view.append_column(_("ID"),        _tool_cols.id);
    _tool_view.append_column(_("Name"),      _tool_cols.name);
    _tool_view.append_column(_("Type"),      _tool_cols.type);
    _tool_view.append_column(_("Ø (mm)"),    _tool_cols.diameter);
    _tool_view.append_column(_("Feed mm/m"), _tool_cols.feed_rate);
    _tool_view.append_column(_("Power %"),   _tool_cols.power_percent);

    _tools_scroll.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    _tools_scroll.add(_tool_view);
    _tools_scroll.set_vexpand(true);
    UI::pack_start(_page_tools, _tools_scroll);

    // Buttons
    _tool_add_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_tool_add));
    _tool_remove_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_tool_remove));
    _tool_buttons.set_margin_start(4);
    _tool_buttons.set_margin_bottom(4);
    UI::pack_start(_tool_buttons, _tool_add_btn,    false, false);
    UI::pack_start(_tool_buttons, _tool_remove_btn, false, false);
    UI::pack_start(_page_tools,   _tool_buttons,    false, false);
}

void CamPanel::_populate_tools_tab()
{
    if (!_job) return;
    _tool_store->clear();
    for (const auto &t : _job->tools) {
        auto row = *_tool_store->append();
        row[_tool_cols.id]           = t.id;
        row[_tool_cols.name]         = t.name;
        row[_tool_cols.type]         = CAM::tool_type_name(t.type);
        row[_tool_cols.diameter]     = t.diameter;
        row[_tool_cols.feed_rate]    = t.feed_rate;
        row[_tool_cols.power_percent]= t.power_percent;
    }
}

void CamPanel::_on_tool_add()
{
    if (!_job) return;

    CAM::CamTool tool;
    tool.id   = _job->next_tool_id();
    tool.name = _("New Tool");
    tool.type = _job->machine.is_sheet_cutting() ?
                CAM::ToolType::KERF_CUTTER : CAM::ToolType::END_MILL;
    tool.diameter   = _job->machine.is_sheet_cutting() ? 0.5 : 6.0;
    tool.feed_rate  = _job->machine.is_sheet_cutting() ? 3000.0 : 1000.0;
    tool.power_percent = _job->machine.is_sheet_cutting() ? 80.0 : 0.0;
    tool.cut_depth  = 0.0;
    tool.pass_depth = 0.0;

    _job->tools.push_back(tool);
    _populate_tools_tab();
    _save_job();
}

void CamPanel::_on_tool_remove()
{
    if (!_job) return;

    auto sel = _tool_view.get_selection();
    auto it = sel->get_selected();
    if (!it) return;

    Glib::ustring id = (*it)[_tool_cols.id];
    auto &tools = _job->tools;
    tools.erase(std::remove_if(tools.begin(), tools.end(),
                               [&id](const CAM::CamTool &t){ return t.id == id.raw(); }),
                tools.end());

    _populate_tools_tab();
    _save_job();
}

// ============================================================================
// Tab 3: Operations
// ============================================================================

void CamPanel::_setup_ops_tab()
{
    _op_store = Gtk::ListStore::create(_op_cols);
    _op_view.set_model(_op_store);
    _op_view.set_vexpand(true);

    _op_view.append_column(_("#"),          _op_cols.order);
    _op_view.append_column(_("Name"),       _op_cols.name);
    _op_view.append_column(_("Type"),       _op_cols.type);
    _op_view.append_column(_("Tool"),       _op_cols.tool_id);

    // Editable "enabled" checkbox column
    auto *rend = Gtk::make_managed<Gtk::CellRendererToggle>();
    auto *col  = Gtk::make_managed<Gtk::TreeViewColumn>(_("On"), *rend);
    col->add_attribute(*rend, "active", _op_cols.enabled);
    rend->signal_toggled().connect([this](const Glib::ustring &path_str) {
        auto it = _op_store->get_iter(path_str);
        if (!it) return;
        bool cur = (*it)[_op_cols.enabled];
        (*it)[_op_cols.enabled] = !cur;
        // update model
        Glib::ustring id = (*it)[_op_cols.id];
        for (auto &op : _job->operations) {
            if (op.id == id.raw()) { op.enabled = !cur; break; }
        }
        _save_job();
    });
    _op_view.append_column(*col);

    _ops_scroll.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    _ops_scroll.add(_op_view);
    _ops_scroll.set_vexpand(true);
    UI::pack_start(_page_ops, _ops_scroll);

    // Buttons
    _op_add_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_op_add));
    _op_remove_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_op_remove));
    _op_assign_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_op_assign_paths));
    _op_assign_btn.set_tooltip_text(_("Assign the currently selected SVG objects as the path source for the highlighted operation"));

    _op_buttons.set_margin_start(4);
    _op_buttons.set_margin_bottom(4);
    UI::pack_start(_op_buttons, _op_add_btn,    false, false);
    UI::pack_start(_op_buttons, _op_remove_btn, false, false);
    UI::pack_start(_op_buttons, _op_assign_btn, false, false);
    UI::pack_start(_page_ops,   _op_buttons,    false, false);
}

void CamPanel::_populate_ops_tab()
{
    if (!_job) return;
    _op_store->clear();
    for (const auto &op : _job->operations) {
        auto row = *_op_store->append();
        row[_op_cols.order]   = op.order;
        row[_op_cols.id]      = op.id;
        row[_op_cols.name]    = op.name;
        row[_op_cols.type]    = CAM::operation_type_name(op.type);
        row[_op_cols.tool_id] = op.tool_id;
        row[_op_cols.enabled] = op.enabled;
    }
}

void CamPanel::_on_op_add()
{
    if (!_job) return;

    CAM::CamOperation op;
    op.id      = _job->next_operation_id();
    op.name    = _("New Operation");
    op.type    = _job->machine.is_sheet_cutting() ?
                 CAM::OperationType::PROFILE : CAM::OperationType::PROFILE;
    op.order   = static_cast<int>(_job->operations.size());
    op.enabled = true;

    // Default to the first tool if any
    if (!_job->tools.empty()) {
        op.tool_id = _job->tools.front().id;
    }

    _job->operations.push_back(op);
    _populate_ops_tab();
    _save_job();
}

void CamPanel::_on_op_remove()
{
    if (!_job) return;

    auto sel = _op_view.get_selection();
    auto it = sel->get_selected();
    if (!it) return;

    Glib::ustring id = (*it)[_op_cols.id];
    auto &ops = _job->operations;
    ops.erase(std::remove_if(ops.begin(), ops.end(),
                             [&id](const CAM::CamOperation &op){ return op.id == id.raw(); }),
              ops.end());

    // Renumber orders
    for (int i = 0; i < static_cast<int>(ops.size()); ++i) {
        ops[i].order = i;
    }

    _populate_ops_tab();
    _save_job();
}

void CamPanel::_on_op_assign_paths()
{
    if (!_job) return;

    // Get selected operation
    auto op_sel = _op_view.get_selection();
    auto op_it  = op_sel->get_selected();
    if (!op_it) {
        if (auto *win = dynamic_cast<Gtk::Window *>(get_toplevel())) {
            Gtk::MessageDialog dlg(*win, _("Please select an operation first."),
                                   false, Gtk::MESSAGE_INFO, Gtk::BUTTONS_OK, true);
            dlg.run();
        }
        return;
    }

    Glib::ustring op_id = (*op_it)[_op_cols.id];

    // Collect selected SVG element ids
    SPDesktop *dt = getDesktop();
    if (!dt) return;

    auto *selection = dt->getSelection();
    if (!selection) return;

    std::vector<std::string> ids;
    for (auto *item : selection->items()) {
        if (item->getId()) {
            ids.push_back(item->getId());
        }
    }

    if (ids.empty()) {
        if (auto *win = dynamic_cast<Gtk::Window *>(get_toplevel())) {
            Gtk::MessageDialog dlg(*win, _("No SVG objects are selected in the canvas."),
                                   false, Gtk::MESSAGE_INFO, Gtk::BUTTONS_OK, true);
            dlg.run();
        }
        return;
    }

    // Update the operation
    for (auto &op : _job->operations) {
        if (op.id == op_id.raw()) {
            op.path_ids = ids;
            break;
        }
    }

    _save_job();

    // Brief status
    if (auto *win = dynamic_cast<Gtk::Window *>(get_toplevel())) {
        Glib::ustring msg = Glib::ustring::compose(
            ngettext("Assigned %1 path to operation \"%2\".",
                     "Assigned %1 paths to operation \"%2\".",
                     static_cast<int>(ids.size())),
            static_cast<int>(ids.size()),
            Glib::ustring((*op_it)[_op_cols.name]));
        Gtk::MessageDialog dlg(*win, msg, false, Gtk::MESSAGE_INFO, Gtk::BUTTONS_OK, true);
        dlg.run();
    }
}

// ============================================================================
// Tab 4: Output
// ============================================================================

void CamPanel::_setup_output_tab()
{
    _output_scroll.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    _output_view.set_editable(false);
    _output_view.set_monospace(true);
    _output_view.set_left_margin(4);
    _output_scroll.add(_output_view);
    _output_scroll.set_vexpand(true);
    UI::pack_start(_page_output, _output_scroll);

    auto *btn_box = Gtk::make_managed<Gtk::Box>(Gtk::ORIENTATION_HORIZONTAL, 4);
    btn_box->set_margin_start(4);
    btn_box->set_margin_bottom(4);

    _generate_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_generate));
    _save_btn.signal_clicked().connect(sigc::mem_fun(*this, &CamPanel::_on_save_gcode));
    _save_btn.set_sensitive(false);

    UI::pack_start(*btn_box, _generate_btn, false, false);
    UI::pack_start(*btn_box, _save_btn,     false, false);
    UI::pack_start(_page_output, *btn_box, false, false);
}

void CamPanel::_on_generate()
{
    if (!_job) return;

    std::string output;
    std::string post_id = _job->machine.post_processor;
    if (post_id.empty()) post_id = "grbl";

    bool ok = CAM::cam_run_post_processor(post_id, *_job, output);

    _output_view.get_buffer()->set_text(output);
    _save_btn.set_sensitive(ok);
}

void CamPanel::_on_save_gcode()
{
    auto *text = _output_view.get_buffer()->get_text().c_str();
    if (!text || !*text) return;

    auto *win = dynamic_cast<Gtk::Window *>(get_toplevel());
    Gtk::FileChooserDialog dlg(win ? *win : Gtk::Window(),
                               _("Save G-code"),
                               Gtk::FILE_CHOOSER_ACTION_SAVE);
    dlg.add_button(_("Cancel"), Gtk::RESPONSE_CANCEL);
    dlg.add_button(_("Save"),   Gtk::RESPONSE_ACCEPT);
    dlg.set_do_overwrite_confirmation(true);
    dlg.set_current_name("output.nc");

    if (dlg.run() == Gtk::RESPONSE_ACCEPT) {
        std::string path = dlg.get_filename();
        try {
            Glib::file_set_contents(path, _output_view.get_buffer()->get_text());
        } catch (Glib::FileError const &e) {
            std::cerr << "CamPanel: failed to save G-code: " << e.what() << std::endl;
        }
    }
}

} // namespace Dialog
} // namespace UI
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
