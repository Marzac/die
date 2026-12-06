/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    culler: exclude geometry and rendering objects from batches
*/

#ifndef CULLER_H
#define CULLER_H

#include "batch.h"
#include "primitives.h"

#include <QVector3D>

/*****************************************************************************/
/**
    \brief Drops the walls the camera cannot see, before the batches reach the renderer
    Seen from above (X, Z): the frustrum is the wedge of the horizontal field of view,
    up to the far distance. Heights and tilt are ignored.
*/
class Culler
{
public:

    /// \brief Copy of a batch with only the walls in or across the frustrum
    /// \param batch nodes, lights and textures copied whole: the wall indices stay valid
    /// \param viewpoint camera position, offset and pan
    static Batch cullFrustrum2D(Batch & batch, const Viewpoint & viewpoint);

private:
    /// \brief Wedge seen from above, vectors in (X, Z)
    typedef struct _Frustrum2D{
        QVector2D origin; ///< camera position
        QVector2D f1; ///< left edge direction, unit (pan - fov / 2)
        QVector2D f2; ///< right edge direction, unit (pan + fov / 2)
        float far; ///< reach, in world units
    } Frustrum2D;

    /// \brief The node is between the edges and within the far distance
    static bool isNodeIn2DFrustrum(const Frustrum2D & f, const Renderer::Node & node);
    /// \brief The segment crosses one of the edges, for segments with both nodes outside
    static bool isSegmentIn2DFrustrum(const Frustrum2D & ft, const Renderer::Node & n1, const Renderer::Node & n2);
    /// \brief The segment [v1, v2] crosses the ray from the origin along dir, up to far
    /// \param v1 segment start, relative to the ray origin
    /// \param v2 segment end, same
    /// \param dir ray direction, unit
    static bool isSegmentCrossing2DRay(const QVector2D & v1, const QVector2D & v2, const QVector2D & dir, float far);

};

#endif // CULLER_H
