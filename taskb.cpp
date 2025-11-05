// taskb.cpp

#include "taskb.h"
#include "plots.h"
#include "mcpp/mcpp.h"
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <functional>

using mcpp::Coordinate;
using mcpp::Coordinate2D;
using mcpp::BlockType;

static inline int widthOf(int a, int b) { return b - a + 1; }
static inline int lengthOf(int a, int b) { return b - a + 1; }

// forward for recursive fallback
static void subdivide_recursive(std::vector<Plot> &rooms, int x0, int z0, int x1, int z1, bool testmode);

// safer, simpler subdivider
void subdivideRooms(std::vector<Plot> &rooms, int x0, int z0, int x1, int z1, bool testmode) {
    rooms.clear();
    if (x1 - x0 + 1 < 4 || z1 - z0 + 1 < 4) return;

    if (testmode) {
        // deterministic 4-way split, but only keep quads >= 4x4
        int mx = (x0 + x1) / 2;
        int mz = (z0 + z1) / 2;
        struct Quad { int ax, az, bx, bz; };
        Quad q[4] = {
            { x0,    z0,    mx - 1, mz - 1 }, // tl
            { mx + 1, z0,    x1,    mz - 1 }, // tr
            { x0,    mz + 1, mx - 1, z1    }, // bl
            { mx + 1, mz + 1, x1,    z1    }  // br
        };
        for (int i = 0; i < 4; ++i) {
            int ax = q[i].ax, az = q[i].az, bx = q[i].bx, bz = q[i].bz;
            if (bx < ax || bz < az) continue;
            int w = widthOf(ax, bx), l = lengthOf(az, bz);
            if (w >= 4 && l >= 4) {
                Plot r;
                r.origin.x = ax; r.origin.z = az;
                r.bound.x  = bx; r.bound.z = bz;
                r.entrance.x = ax; r.entrance.z = az;
                rooms.push_back(r);
            }
        }
        if (rooms.empty()) { // fallback: whole area as one room
            Plot r;
            r.origin.x = x0; r.origin.z = z0;
            r.bound.x  = x1; r.bound.z  = z1;
            r.entrance.x = x0; r.entrance.z = z0;
            rooms.push_back(r);
        }
        return;
    }

    // non-testmode: a simple recursive algorithm with checks
    subdivide_recursive(rooms, x0, z0, x1, z1, testmode);

    // post-filter small rooms (safety)
    std::vector<Plot> good;
    for (auto &r : rooms) {
        if (widthOf(r.origin.x, r.bound.x) >= 4 && lengthOf(r.origin.z, r.bound.z) >= 4) good.push_back(r);
    }
    rooms.swap(good);
}

// simple recursive implementation
static void subdivide_recursive(std::vector<Plot> &rooms, int x0, int z0, int x1, int z1, bool /*testmode*/) {
    if (x1 - x0 + 1 < 4 || z1 - z0 + 1 < 4) return;

    int w = x1 - x0 + 1;
    int l = z1 - z0 + 1;

    // if small enough, accept as room
    if (w <= 8 && l <= 8) {
        Plot r;
        r.origin.x = x0; r.origin.z = z0;
        r.bound.x  = x1; r.bound.z  = z1;
        r.entrance.x = x0; r.entrance.z = z0;
        rooms.push_back(r);
        return;
    }

    // split along bigger axis, ensure min 4 on sides
    if (w >= l) {
        int minS = x0 + 4, maxS = x1 - 4;
        if (minS > maxS) {
            Plot r; r.origin.x = x0; r.origin.z = z0; r.bound.x = x1; r.bound.z = z1; r.entrance.x = x0; r.entrance.z = z0;
            rooms.push_back(r);
            return;
        }
        int split = (minS + maxS) / 2; // deterministic-ish
        subdivide_recursive(rooms, x0, z0, split - 1, z1, false);
        subdivide_recursive(rooms, split + 1, z0, x1, z1, false);
    } else {
        int minS = z0 + 4, maxS = z1 - 4;
        if (minS > maxS) {
            Plot r; r.origin.x = x0; r.origin.z = z0; r.bound.x = x1; r.bound.z = z1; r.entrance.x = x0; r.entrance.z = z0;
            rooms.push_back(r);
            return;
        }
        int split = (minS + maxS) / 2;
        subdivide_recursive(rooms, x0, z0, x1, split - 1, false);
        subdivide_recursive(rooms, x0, split + 1, x1, z1, false);
    }
}

// Build house: fix order so we don't overwrite walls.
void buildHouse(mcpp::MinecraftConnection &mc, const Plot &p, bool testmode) {
    static int nextH = 6;
    int height = testmode ? (nextH++) : (6 + (rand() % 15));
    if (height > 20) height = 20;

    // sample block types
    Coordinate sample = mc.fillHeight(Coordinate2D{p.origin.x + 1, p.origin.z + 1});
    BlockType wallBlock = mc.getBlock(sample);
    Coordinate high = sample; high.y += 30;
    BlockType airBlock = mc.getBlock(high);

    // compute basey by sampling interior first (avoid INT32_MIN pattern)
    int basey = mc.getHeight(Coordinate2D{p.origin.x + 1, p.origin.z + 1});
    for (int x = p.origin.x + 1; x <= p.bound.x - 1; ++x) {
        for (int z = p.origin.z + 1; z <= p.bound.z - 1; ++z) {
            int h = mc.getHeight(Coordinate2D{x, z});
            if (h > basey) basey = h;
        }
    }

    // clear interior area to air first (so walls don't get clobbered)
    for (int x = p.origin.x + 1; x <= p.bound.x - 1; ++x) {
        for (int z = p.origin.z + 1; z <= p.bound.z - 1; ++z) {
            for (int y = basey + 1; y <= basey + height; ++y) {
                mc.setBlock(Coordinate{x, y, z}, airBlock);
            }
        }
    }

    // outer walls (one block thick)
    for (int x = p.origin.x + 1; x <= p.bound.x - 1; ++x) {
        for (int y = basey + 1; y <= basey + height; ++y) {
            mc.setBlock(Coordinate{x, y, p.origin.z + 1}, wallBlock);
            mc.setBlock(Coordinate{x, y, p.bound.z - 1}, wallBlock);
        }
    }
    for (int z = p.origin.z + 1; z <= p.bound.z - 1; ++z) {
        for (int y = basey + 1; y <= basey + height; ++y) {
            mc.setBlock(Coordinate{p.origin.x + 1, y, z}, wallBlock);
            mc.setBlock(Coordinate{p.bound.x - 1, y, z}, wallBlock);
        }
    }

    // roof (flat)
    int roofy = basey + height + 1;
    for (int x = p.origin.x + 1; x <= p.bound.x - 1; ++x) {
        for (int z = p.origin.z + 1; z <= p.bound.z - 1; ++z) {
            mc.setBlock(Coordinate{x, roofy, z}, wallBlock);
        }
    }

    // interior region for subdividing rooms
    int ix0 = p.origin.x + 2, iz0 = p.origin.z + 2;
    int ix1 = p.bound.x - 2, iz1 = p.bound.z - 2;
    if (ix1 - ix0 + 1 < 4 || iz1 - iz0 + 1 < 4) {
        // too small, mark a floor tile and return
        Coordinate pos = mc.fillHeight(Coordinate2D{ix0, iz0});
        pos.y += 1;
        mc.setBlock(pos, wallBlock);
        return;
    }

    std::vector<Plot> rooms;
    subdivideRooms(rooms, ix0, iz0, ix1, iz1, testmode);

    // thin interior walls at floor+1
    for (auto &r : rooms) {
        for (int x = r.origin.x; x <= r.bound.x; ++x) {
            Coordinate c1{x, mc.getHeight(Coordinate2D{x, r.origin.z}) + 1, r.origin.z};
            mc.setBlock(c1, wallBlock);
            Coordinate c2{x, mc.getHeight(Coordinate2D{x, r.bound.z}) + 1, r.bound.z};
            mc.setBlock(c2, wallBlock);
        }
        for (int z = r.origin.z; z <= r.bound.z; ++z) {
            Coordinate c1{r.origin.x, mc.getHeight(Coordinate2D{r.origin.x, z}) + 1, z};
            mc.setBlock(c1, wallBlock);
            Coordinate c2{r.bound.x, mc.getHeight(Coordinate2D{r.bound.x, z}) + 1, z};
            mc.setBlock(c2, wallBlock);
        }
    }

    placeDoorsAndFurniture(mc, p, rooms, testmode);
}

// make small door gaps and place simple furniture in center of rooms
void placeDoorsAndFurniture(mcpp::MinecraftConnection &mc, const Plot & /*buildingPlot*/, const std::vector<Plot> &rooms, bool /*testmode*/) {
    // doors: if rooms touch, carve 2-high gap
    for (size_t i = 0; i < rooms.size(); ++i) {
        for (size_t j = i + 1; j < rooms.size(); ++j) {
            const Plot &a = rooms[i];
            const Plot &b = rooms[j];

            // x-adjacent
            if (a.bound.x + 1 == b.origin.x || b.bound.x + 1 == a.origin.x) {
                int lo = std::max(a.origin.z, b.origin.z);
                int hi = std::min(a.bound.z, b.bound.z);
                if (lo <= hi) {
                    int wz = lo + (hi - lo) / 2;
                    int wx = (a.bound.x + 1 == b.origin.x) ? a.bound.x : b.bound.x;
                    Coordinate base = mc.fillHeight(Coordinate2D{wx, wz});
                    int hy = base.y + 1;
                    // carve a 2-block-high doorway (set to air-like block via sampled high block)
                    Coordinate airCoord = mc.fillHeight(Coordinate2D{wx, wz}); airCoord.y += 30;
                    BlockType airType = mc.getBlock(airCoord);
                    mc.setBlock(Coordinate{wx, hy, wz}, airType);
                    mc.setBlock(Coordinate{wx, hy + 1, wz}, airType);
                }
            }

            // z-adjacent
            if (a.bound.z + 1 == b.origin.z || b.bound.z + 1 == a.origin.z) {
                int lo = std::max(a.origin.x, b.origin.x);
                int hi = std::min(a.bound.x, b.bound.x);
                if (lo <= hi) {
                    int wx = lo + (hi - lo) / 2;
                    int wz = (a.bound.z + 1 == b.origin.z) ? a.bound.z : b.bound.z;
                    Coordinate base = mc.fillHeight(Coordinate2D{wx, wz});
                    int hy = base.y + 1;
                    Coordinate airCoord = mc.fillHeight(Coordinate2D{wx, wz}); airCoord.y += 30;
                    BlockType airType = mc.getBlock(airCoord);
                    mc.setBlock(Coordinate{wx, hy, wz}, airType);
                    mc.setBlock(Coordinate{wx, hy + 1, wz}, airType);
                }
            }
        }
    }

    // furniture: place one marker roughly at room center (alternating type)
    for (size_t i = 0; i < rooms.size(); ++i) {
        const Plot &r = rooms[i];
        int fx = (r.origin.x + r.bound.x) / 2;
        int fz = (r.origin.z + r.bound.z) / 2;
        Coordinate pos = mc.fillHeight(Coordinate2D{fx, fz});
        pos.y += 1;
        // pick block from a corner sample (simple student approach)
        BlockType chosen = (i % 2 == 0)
            ? mc.getBlock(mc.fillHeight(Coordinate2D{r.origin.x, r.origin.z}))
            : mc.getBlock(mc.fillHeight(Coordinate2D{r.bound.x, r.bound.z}));
        mc.setBlock(pos, chosen);
    }
}
