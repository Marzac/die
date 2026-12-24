/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    procedural geometry generators
*/

#include "tools.h"
#include "primitives.h"

#include <math.h>

static constexpr int TOOLS_NODES_MAX = 65535;

/*****************************************************************************/
static void addNode(Map & map, const QVector3D & pos)
{
    Node n{};
    n.pos = pos;
    n.flags = NODE_FLAG_USED;
    n.layerID = LAYER_ID_NONE;
    n.selected = true;
    map.nodes.append(n);
}

static void addWall(Map & map, int n1, int n2, float height, const Surface & front, const Surface & floor, const Surface & ceiling, uint16_t flags)
{
    Wall w{};
    w.nodeID1 = n1;
    w.nodeID2 = n2;
    w.height = height;
    w.surfaces[WALL_SURFACE_FRONT] = front;
    w.surfaces[WALL_SURFACE_BACK] = front;
    w.surfaces[WALL_SURFACE_CEILING] = ceiling;
    w.surfaces[WALL_SURFACE_FLOOR] = floor;
    w.flags = flags;
    w.selected = true;
    map.walls.append(w);
    map.computeWall(map.walls.count() - 1);
}

/*****************************************************************************/
bool Tools::generateStaircase(Map & map, const StaircaseParams & p)
{
    if (p.steps < 1) return false;
    if (p.height <= 0.0f || p.width <= 0.0f || p.length <= 0.0f) return false;

    int noNodes = (p.steps + 1) * 2 + (p.steps - 1) * 2;
    if (p.ceiling) noNodes += (p.steps - 1) * 2;
    if (map.nodes.count() + noNodes > TOOLS_NODES_MAX) return false;

    const Surface & fall = p.surfaces[STAIRCASE_SURFACE_STEPFALL];
    const Surface & top  = p.surfaces[STAIRCASE_SURFACE_STEPTOP];
    const Surface & side = p.surfaces[STAIRCASE_SURFACE_SIDES];
    const Surface & floor = p.floor ? p.surfaces[STAIRCASE_SURFACE_FLOOR] : top;
    const Surface & ceiling = p.ceiling ? p.surfaces[STAIRCASE_SURFACE_CEILING] : top;

    float a = p.pan * D2R;
    QVector3D vl(cosf(a), 0.0f, -sinf(a));
    QVector3D vf(vl.z(), 0.0f, -vl.x());

    float stepHeight = p.height / (float) p.steps;
    QVector3D stepSide  = vl * p.width * 0.5f;
    QVector3D stepFront = vf * (p.length / (float) p.steps);
    QVector3D base = p.center - 0.5f * vf * p.length;

// Ground nodes, bottom to top end
    int floorBase = map.nodes.count();
    for (int s = 0; s <= p.steps; s++) {
        QVector3D q = base + (float) s * stepFront;
        addNode(map, q - stepSide);
        addNode(map, q + stepSide);
    }

// Riser bases; the first riser stands on the ground nodes
    int fallBase = map.nodes.count();
    for (int s = 1; s < p.steps; s++) {
        QVector3D q = base + (float) s * stepFront + QVector3D(0.0f, (float) s * stepHeight, 0.0f);
        addNode(map, q - stepSide);
        addNode(map, q + stepSide);
    }
    auto riser = [&](int s, int k) {return s == 0 ? floorBase + k : fallBase + (s - 1) * 2 + k;};

// Bases of the upper side walls
    int upperBase = map.nodes.count();
    if (p.ceiling) {
        for (int s = 0; s < p.steps - 1; s++) {
            QVector3D q = base + (float) s * stepFront + QVector3D(0.0f, (float)(s + 1) * stepHeight, 0.0f);
            addNode(map, q - stepSide);
            addNode(map, q + stepSide);
        }
    }

    uint16_t outer = WALL_FLAG_BACKCULLED | WALL_FLAG_FLOOR_BACK;
    if (p.floor) outer |= WALL_FLAG_FLOOR_FRONT;

// One ceiling surface serves both sides: the top tread takes the ceiling texture
    uint16_t topFlags = outer | WALL_FLAG_CEILING_BACK;
    if (p.ceiling) topFlags |= WALL_FLAG_CEILING_FRONT;
    const Surface & lastTop = p.ceiling ? ceiling : top;

// Stepped sides
    for (int s = 0; s < p.steps; s++) {
        bool last = s == p.steps - 1;
        float h = (float)(s + 1) * stepHeight;
        uint16_t flags = last ? topFlags : outer | WALL_FLAG_CEILING_BACK;
        addWall(map, floorBase + s * 2 + 0, floorBase + (s + 1) * 2 + 0, h, side, floor, last ? lastTop : top, flags);
        addWall(map, floorBase + (s + 1) * 2 + 1, floorBase + s * 2 + 1, h, side, floor, last ? lastTop : top, flags);
    }

// Two-sided upper sides, from each step to the top
    if (p.ceiling) {
        for (int s = 0; s < p.steps - 1; s++) {
            float h = p.height - (float)(s + 1) * stepHeight;
            addWall(map, upperBase + s * 2 + 0, riser(s + 1, 0), h, side, floor, ceiling, WALL_FLAG_CEILING_FRONT);
            addWall(map, riser(s + 1, 1), upperBase + s * 2 + 1, h, side, floor, ceiling, WALL_FLAG_CEILING_FRONT);
        }
    }

// Back wall
    addWall(map, floorBase + p.steps * 2 + 0, floorBase + p.steps * 2 + 1, p.height, side, floor, lastTop, topFlags);

// Risers
    for (int s = 0; s < p.steps; s++) {
        uint16_t flags = WALL_FLAG_BACKCULLED | WALL_FLAG_CEILING_BACK;
        flags |= s == 0 ? WALL_FLAG_FLOOR_BACK : WALL_FLAG_FLOOR_FRONT;
        if (s == 0 && p.floor) flags |= WALL_FLAG_FLOOR_FRONT;
        addWall(map, riser(s, 1), riser(s, 0), stepHeight, fall, s == 0 ? floor : top, s == p.steps - 1 ? lastTop : top, flags);
    }
    return true;
}
