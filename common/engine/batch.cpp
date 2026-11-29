/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    geometry batch: world space nodes, walls, lights and textures, filled by the maps
*/

#include "batch.h"

/*****************************************************************************/
Batch::Batch() :
    version(0)
{
}

void Batch::clear()
{
    nodes.clear();
    walls.clear();
    lights.clear();
    textures.clear();
    version++;
}

/*****************************************************************************/
uint16_t Batch::nodeAdd(const QVector3D & pos, uint16_t flags)
{
    Renderer::Node n;
    n.pos = pos;
    n.flags = flags;
    nodes.append(n);
    return (uint16_t)(nodes.count() - 1);
}

uint16_t Batch::textureAdd(const Texture & texture)
{
// The same strip passed twice (a map in two passes) is registered once
    for (int i = 0; i < textures.count(); i++)
        if (textures[i].pixels == texture.pixels) return (uint16_t)i;
    textures.append(texture);
    return (uint16_t)(textures.count() - 1);
}
