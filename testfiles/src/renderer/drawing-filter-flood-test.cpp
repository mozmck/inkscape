// SPDX-License-Identifier: GPL-2.0-or-later

#include "renderer/drawing-filters/flood.h"
#include "drawing-testbase.h"
#include "surface-testbase.h"

using namespace Inkscape::Renderer;

TEST(DrawingFloodTest, SameSpace)
{
    auto background = std::make_shared<Surface>(Geom::IntPoint(21, 21));
    auto source = std::make_shared<Surface>(Geom::IntPoint(21, 21));

    
}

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
