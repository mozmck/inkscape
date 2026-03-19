// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * @brief CAM dock panel – header
 *
 * Provides a dockable panel that lets users create and manage CAM jobs
 * (tools, machine settings, machining operations) directly inside Inkscape.
 * Job data is stored in the SVG document using the `inkscape:cam-*` namespace
 * so that the file remains valid for standard SVG viewers.
 */
/*
 * Authors:
 *   (see git history)
 *
 * Copyright (C) 2024 Authors
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_UI_DIALOG_CAM_PANEL_H
#define SEEN_INKSCAPE_UI_DIALOG_CAM_PANEL_H

#include <memory>

#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/comboboxtext.h>
#include <gtkmm/entry.h>
#include <gtkmm/label.h>
#include <gtkmm/liststore.h>
#include <gtkmm/notebook.h>
#include <gtkmm/scrolledwindow.h>
#include <gtkmm/spinbutton.h>
#include <gtkmm/textview.h>
#include <gtkmm/treeview.h>

#include "ui/dialog/dialog-base.h"

namespace Inkscape {
namespace CAM {
    struct CamJob;
} // namespace CAM

namespace UI {
namespace Dialog {

/**
 * Dockable CAM panel.
 *
 * Provides four tabs:
 *  - **Job / Machine** – job name, machine type and work-envelope settings
 *  - **Tools**         – tool library (add / edit / remove tools)
 *  - **Operations**    – ordered list of machining operations (add / edit / remove)
 *  - **Output**        – select post-processor and generate G-code
 */
class CamPanel final : public DialogBase
{
public:
    CamPanel();
    ~CamPanel() final;

protected:
    void documentReplaced() final;
    void desktopReplaced() final;

private:
    // -----------------------------------------------------------------------
    // Data
    // -----------------------------------------------------------------------
    std::unique_ptr<CAM::CamJob> _job;

    void _load_job();
    void _save_job();

    // -----------------------------------------------------------------------
    // Top-level layout
    // -----------------------------------------------------------------------
    Gtk::Notebook _notebook;

    // -----------------------------------------------------------------------
    // Tab 1: Job / Machine
    // -----------------------------------------------------------------------
    Gtk::Box          _page_job{Gtk::ORIENTATION_VERTICAL, 4};
    Gtk::Entry        _job_name_entry;
    Gtk::ComboBoxText _machine_type_combo;
    Gtk::Entry        _machine_name_entry;
    Gtk::SpinButton  *_bed_width_spin{nullptr};
    Gtk::SpinButton  *_bed_height_spin{nullptr};
    Gtk::SpinButton  *_bed_depth_spin{nullptr};
    Gtk::SpinButton  *_safe_z_spin{nullptr};
    Gtk::SpinButton  *_max_feed_spin{nullptr};
    Gtk::ComboBoxText _post_combo;

    void _setup_job_tab();
    void _populate_job_tab();
    void _on_job_tab_changed();
    void _refresh_post_list();

    // -----------------------------------------------------------------------
    // Tab 2: Tools
    // -----------------------------------------------------------------------
    Gtk::Box          _page_tools{Gtk::ORIENTATION_VERTICAL, 4};
    Gtk::ScrolledWindow _tools_scroll;

    struct ToolColumns : public Gtk::TreeModel::ColumnRecord {
        Gtk::TreeModelColumn<Glib::ustring> id;
        Gtk::TreeModelColumn<Glib::ustring> name;
        Gtk::TreeModelColumn<Glib::ustring> type;
        Gtk::TreeModelColumn<double>        diameter;
        Gtk::TreeModelColumn<double>        feed_rate;
        Gtk::TreeModelColumn<double>        power_percent;
        ToolColumns() {
            add(id); add(name); add(type);
            add(diameter); add(feed_rate); add(power_percent);
        }
    } _tool_cols;

    Glib::RefPtr<Gtk::ListStore> _tool_store;
    Gtk::TreeView                _tool_view;

    Gtk::Box          _tool_buttons{Gtk::ORIENTATION_HORIZONTAL, 4};
    Gtk::Button       _tool_add_btn;
    Gtk::Button       _tool_remove_btn;

    void _setup_tools_tab();
    void _populate_tools_tab();
    void _on_tool_add();
    void _on_tool_remove();

    // -----------------------------------------------------------------------
    // Tab 3: Operations
    // -----------------------------------------------------------------------
    Gtk::Box          _page_ops{Gtk::ORIENTATION_VERTICAL, 4};
    Gtk::ScrolledWindow _ops_scroll;

    struct OpColumns : public Gtk::TreeModel::ColumnRecord {
        Gtk::TreeModelColumn<int>           order;
        Gtk::TreeModelColumn<Glib::ustring> id;
        Gtk::TreeModelColumn<Glib::ustring> name;
        Gtk::TreeModelColumn<Glib::ustring> type;
        Gtk::TreeModelColumn<Glib::ustring> tool_id;
        Gtk::TreeModelColumn<bool>          enabled;
        OpColumns() {
            add(order); add(id); add(name); add(type); add(tool_id); add(enabled);
        }
    } _op_cols;

    Glib::RefPtr<Gtk::ListStore> _op_store;
    Gtk::TreeView                _op_view;

    Gtk::Box          _op_buttons{Gtk::ORIENTATION_HORIZONTAL, 4};
    Gtk::Button       _op_add_btn;
    Gtk::Button       _op_remove_btn;
    Gtk::Button       _op_assign_btn;

    void _setup_ops_tab();
    void _populate_ops_tab();
    void _on_op_add();
    void _on_op_remove();
    void _on_op_assign_paths();

    // -----------------------------------------------------------------------
    // Tab 4: Output
    // -----------------------------------------------------------------------
    Gtk::Box          _page_output{Gtk::ORIENTATION_VERTICAL, 4};
    Gtk::TextView     _output_view;
    Gtk::ScrolledWindow _output_scroll;
    Gtk::Button       _generate_btn;
    Gtk::Button       _save_btn;

    void _setup_output_tab();
    void _on_generate();
    void _on_save_gcode();
};

} // namespace Dialog
} // namespace UI
} // namespace Inkscape

#endif // SEEN_INKSCAPE_UI_DIALOG_CAM_PANEL_H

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
