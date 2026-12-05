/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    procedural geometry generators
*/

#ifndef TOOLS_H
#define TOOLS_H

#include "map.h"
#include "mapobjects.h"

#include <QVector3D>

/*****************************************************************************/
typedef enum {
    STAIRCASE_SURFACE_STEPFALL = 0,
    STAIRCASE_SURFACE_STEPTOP,
    STAIRCASE_SURFACE_SIDES,
    STAIRCASE_SURFACE_FLOOR,
    STAIRCASE_SURFACE_CEILING,
    STAIRCASE_SURFACES_COUNT,
} STAIRCASE_SURFACES;

/**
    \brief Staircase generator parameters
*/
typedef struct {
    QVector3D center;       ///< footprint center, at ground level
    float pan;              ///< ascends toward the pan direction
    float height;
    float width;
    float length;
    int steps;
    bool floor;             ///< floor around the base
    bool ceiling;           ///< ceiling around the top
    Surface surfaces[STAIRCASE_SURFACES_COUNT];
} StaircaseParams;

/*****************************************************************************/
/**
    \brief Generators adding selected nodes and walls to a map
*/
class Tools
{
public:
    static bool generateStaircase(Map & map, const StaircaseParams & p);
};

#endif // TOOLS_H
