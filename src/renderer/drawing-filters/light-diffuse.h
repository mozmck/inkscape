// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * feDiffuseLighting renderer
 *
 * Authors:
 *   Niko Kiirala <niko@kiirala.com>
 *   Jean-Rene Reinhard <jr@komite.net>
 *
 * Copyright (C) 2007 authors
 *
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef SEEN_INKSCAPE_RENDERER_DRAWING_FILTER_LIGHT_DIFFUSE_H
#define SEEN_INKSCAPE_RENDERER_DRAWING_FILTER_LIGHT_DIFFUSE_H

#include <optional>
#include "enums.h"
#include "primitive.h"

class SPFeDistantLight;
class SPFePointLight;
class SPFeSpotLight;

namespace Inkscape::Renderer::DrawingFilter {

class DiffuseLighting : public Primitive
{
public:
    DiffuseLighting();
    ~DiffuseLighting() override;

    void render_cairo(FilterSlot &slot) const override;
    void area_enlarge(Geom::IntRect &area, Geom::Affine const &trans) const override;
    double complexity(Geom::Affine const &ctm) const override;

    union {
        DistantLightData distant;
        PointLightData point;
        SpotLightData spot;
    } light;
    LightType light_type;
    double diffuseConstant;
    double surfaceScale;
    Colors::Color lighting_color;

    Glib::ustring name() const override { return "Diffuse Lighting"; }
};

} // namespace Filters
} // namespace Inkscape::Renderer::DrawingFilter

#endif // SEEN_INKSCAPE_RENDERER_DRAWING_FILTER_LIGHT_DIFFUSE_H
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
