#ifndef TASKB_H
#define TASKB_H

#include "plots.h"
#include "mcpp/mcpp.h"
#include <vector>

// Build the house (uses mcpp connection).
void buildHouse(mcpp::MinecraftConnection &mc, const Plot &p, bool testmode);

// Split an interior area into rooms.
void subdivideRooms(std::vector<Plot> &rooms, int x0, int z0, int x1, int z1, bool testmode);

// Place doors and simple furniture markers.
void placeDoorsAndFurniture(mcpp::MinecraftConnection &mc,
                            const Plot &buildingPlot,
                            const std::vector<Plot> &rooms,
                            bool testmode);

#endif // TASKB_H
