#include "lpe-zigzag.h"
#include <glibmm/i18n.h>
#include "display/curve.h"
#include "helper/geom.h"
#include "2geom/pathvector.h"
#include "2geom/bezier-utils.h"

namespace Inkscape {
namespace LivePathEffect {

// Parameter initialization matching 1.5+ API
LPEZigZag::LPEZigZag(LivePathEffectObject *lpeobject)
    : Effect(lpeobject),
      subdivisions(_("Subdivisions"), _("Number of subdivisions"), "subdivisions", _("Subdivisions"), 2, 1, 100, 1, 10, this),
      offset(_("Offset"), _("Displacement amount"), "offset", _("Offset"), 1.0, 0.0, 100.0, 0.1, 1.0, this),
      is_absolute(_("Absolute"), _("Use absolute units"), "is_absolute", _("Absolute"), true, this)
{
    registerParameter(&subdivisions);
    registerParameter(&offset);
    registerParameter(&is_absolute);
}

void LPEZigZag::resetDefaults(SPItem const* item) {
    Effect::resetDefaults(item);
}

double LPEZigZag::getTotalLength(const Geom::PathVector &pathv) const {
    return Geom::length(pathv); // Use 2geom's length function
}

Geom::Point LPEZigZag::computeNormal(const std::vector<Geom::Point> &nodes, size_t i) const {
    // ... [existing code] ...
    return dir.isZero() ? Geom::Point(0,0) : Geom::rot90(dir.normalized()); // Use Geom::rot90
}

void LPEZigZag::doEffect(SPCurve *curve) {
    Geom::PathVector const original_pathv = curve->get_pathvector();
    if (original_pathv.empty()) return;

    Geom::PathVector result_pathv;
    const double total_length = getTotalLength(original_pathv);
    const double effective_offset = is_absolute.get_value() ? 
        offset.get_value() : 
        offset.get_value() * total_length;

    for (auto const &path : original_pathv) {
        std::vector<Geom::Point> nodes;
        for (auto const &c : path) {
            std::vector<double> ts = {0.0};
            const int subdiv = subdivisions.get_value();
            for (int i = 1; i <= subdiv; ++i) {
                ts.push_back(static_cast<double>(i) / (subdiv + 1));
            }
            ts.push_back(1.0);

            std::vector<Geom::Curve*> subdivided;
            Geom::bezier_utils::subdivide(c, ts, subdivided); // Correct subdivision method
            
            for (auto seg : subdivided) {
                nodes.push_back(seg->initialPoint());
                delete seg;
            }
            nodes.push_back(c.finalPoint());
        }

        // ... [rest of node processing] ...
    }

    curve->set_pathvector(result_pathv);
}

// Registration (MUST be in global namespace)
LPEEffectRegistry<LPEZigZag> LPEZigZag::reg("zigzag");

} // namespace LivePathEffect
} // namespace Inkscape