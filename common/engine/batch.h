/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    geometry batch: world space nodes, walls, lights and textures, filled by the maps
*/

#ifndef BATCH_H
#define BATCH_H

#include "renderer.h"

#include <QVector>
#include <stdint.h>

/*****************************************************************************/
/// \brief Map contents to pass into a batch
typedef enum : uint16_t {
    PASS_WALLS = 0x0001, ///< the map walls and all its nodes
    PASS_DOORS = 0x0002, ///< door geometry
    PASS_LIFTS = 0x0004, ///< lift geometry
    PASS_SPRITES = 0x0010, ///< one wall per sprite
    PASS_LIGHTS_STILL = 0x0020, ///< constant color lights
    PASS_LIGHTS_ANIMATED = 0x0040, ///< changing color lights
    PASS_LIGHTS = PASS_LIGHTS_STILL | PASS_LIGHTS_ANIMATED, ///< all the lights
    PASS_ALL = 0x007F, ///< everything
    PASS_TEXTURED = PASS_WALLS | PASS_DOORS | PASS_LIFTS | PASS_SPRITES, ///< need the texture strip
} PASS_CONTENTS;

/*****************************************************************************/
/**
    \brief Self-contained geometry, in world space
    The node, texture and light indices are local to the batch: the renderer
    offsets them when the batch is appended. The batch belongs to its consumer,
    who decides what goes in and when to rebuild it.
*/
class Batch
{
public:
    /// \brief Empty batch, version 0
    Batch();

    /// \brief Empty the batch and bump its version
    void clear();

    /// \brief Append a node, return its index in the batch
    /// \param pos world position
    uint16_t nodeAdd(const QVector3D & pos);

    /// \brief Index of a texture in the batch, added on first use
    /// \param texture matched on its pixels: one entry per texture strip
    uint16_t textureAdd(const Texture & texture);

    QVector<Renderer::Node> nodes; ///< world positions, indexed by the walls and lights
    QVector<Renderer::Wall> walls; ///< walls, doors, lifts and sprites, all as walls
    QVector<Renderer::Light> lights; ///< still and animated lights
    QVector<Texture> textures; ///< texture strips, indexed by the walls

    uint32_t version; ///< bumped by clear()
};

#endif // BATCH_H
