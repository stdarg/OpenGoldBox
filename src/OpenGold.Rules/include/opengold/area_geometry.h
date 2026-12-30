#ifndef OPENGOLD_AREA_GEOMETRY_H
#define OPENGOLD_AREA_GEOMETRY_H

#include "opengold/rules.h"

namespace opengold::rules
{
// A solid aim point can be the last square of the aiming ray or the first
// square of the effect ray. Any other obstacle still blocks the line.
[[nodiscard]] bool clear_area_line(const Battlefield &board, Cell from, Cell to, Cell aim);
} // namespace opengold::rules
#endif
