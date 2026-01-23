// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * feImage filter primitive renderer
 *
 * Authors:
 *   Niko Kiirala <niko@kiirala.com>
 *
 * Copyright (C) 2007 authors
 *
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_RENDERER_DRAWING_FILTER_IMAGE_H
#define SEEN_INKSCAPE_RENDERER_DRAWING_FILTER_IMAGE_H

#include <memory>
#include <string>

#include "primitive.h"

namespace Inkscape::Renderer::DrawingFilter {

class Image : public Primitive
{
public:
    void update() override;
    void render_cairo(FilterSlot &slot) const override;
    bool can_handle_affine(Geom::Affine const &) const override;
    double complexity(Geom::Affine const &ctm) const override;

    void set_document(SPDocument *document);
    void set_href(char const *href);
    void set_align(unsigned align);
    void set_clip(unsigned clip);

    Glib::ustring name() const override { return Glib::ustring("Image"); }

    Inkscape::DrawingItem *item;
    bool from_element = false;

    unsigned aspect_align, aspect_clip;
};

} // namespace Inkscape::Renderer::DrawingFilter

#endif // SEEN_INKSCAPE_RENDERER_DRAWING_FILTER_IMAGE_H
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
