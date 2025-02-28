#ifndef INKSCAPE_LPE_ZIGZAG_H
#define INKSCAPE_LPE_ZIGZAG_H

#include "live_effects/effect.h"
#include "live_effects/parameter/parameter.h"
#include "live_effects/parameter/bool.h"
#include "live_effects/parameter/integer.h"
#include "live_effects/parameter/scalar-param.h"

namespace Inkscape {
namespace LivePathEffect {

class LPEZigZag : public Effect {
public:
    LPEZigZag(LivePathEffectObject *lpeobject);
    ~LPEZigZag() override;

    void doEffect(SPCurve *curve) override;
    void resetDefaults(SPItem *item) override;

    IntegerParam subdivisions;
    ScalarParam offset;
    BoolParam is_absolute;

private:
    Geom::Point computeNormal(const std::vector<Geom::Point> &nodes, size_t i) const;
    double getTotalLength(const Geom::PathVector &pathv) const;

    // Prohibit copy/assign
    LPEZigZag(const LPEZigZag&) = delete;
    LPEZigZag& operator=(const LPEZigZag&) = delete;
};

} // namespace LivePathEffect
} // namespace Inkscape

#endif // INKSCAPE_LPE_ZIGZAG_H