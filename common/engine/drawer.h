/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    2d engine: textured quads and triangles, drawn in software
*/

#ifndef DRAWER_H
#define DRAWER_H

    #include "primitives.h"

    #include <QImage>

    #include <stdint.h>

    // Vertex UVs (us / vs) are normalised: 0.0 .. 1.0 spans one texture tile.
    // Bilinear, wrapping texels, alpha blended over the image (32-bit), clipped to it.

    /// \brief Draw a quad, as the triangles (0, 1, 2) and (0, 2, 3)
    void drawerQuad(QImage & image, const Quad * quad, const Texture & texture);
    /// \brief Draw a triangle, in any vertex order
    void drawerTriangle(QImage & image, const Triangle * triangle, const Texture & texture);

#endif //DRAWER_H