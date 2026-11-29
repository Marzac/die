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
    PASS_WALLS = 0x0001,
    PASS_DOORS = 0x0002,
    PASS_LIFTS = 0x0004,
    PASS_STAIRCASES = 0x0008,
    PASS_SPRITES = 0x0010,
    PASS_LIGHTS_STILL = 0x0020, ///< constant color, drawn once into the still glowmap
    PASS_LIGHTS_ANIMATED = 0x0040,
    PASS_LIGHTS = PASS_LIGHTS_STILL | PASS_LIGHTS_ANIMATED,
    PASS_ALL = 0x007F,
    PASS_TEXTURED = PASS_WALLS | PASS_DOORS | PASS_LIFTS | PASS_STAIRCASES | PASS_SPRITES, ///< need the texture strip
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
    Batch();

    /// \brief Empty the batch and bump its version
    void clear();

    /// \brief Append a node, return its index in the batch
    uint16_t nodeAdd(const QVector3D & pos, uint16_t flags);

    /// \brief Index of a texture in the batch, added on first use
    uint16_t textureAdd(const Texture & texture);

    QVector<Renderer::Node> nodes;
    QVector<Renderer::Wall> walls;
    QVector<Renderer::Light> lights;
    QVector<Texture> textures;

    uint32_t version; ///< bumped by clear(), lets the readers cache what they derive
};

#endif // BATCH_H
