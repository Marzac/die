/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    culler: exclude geometry and rendering objects from batches
*/

#include "culler.h"

#include "batch.h"
#include "renderer.h"

#include <math.h>


/*****************************************************************************/
Batch Culler::cullFrustrum2D(Batch & batch, const Viewpoint & viewpoint)
{
    Frustrum2D ft;
    float fov = renderer.getFOVAngle();

    QVector3D pos = viewpoint.pos + viewpoint.offset;
    ft.origin = QVector2D(pos.x(), pos.z());
    float a1 = (viewpoint.pan - fov * 0.5f) * D2R;
    ft.f1 = QVector2D(cosf(a1), sinf(a1));
    float a2 = (viewpoint.pan + fov * 0.5f) * D2R;
    ft.f2 = QVector2D(cosf(a2), sinf(a2));
    ft.far = renderer.getFOVDistanceFar();

    Batch culled;
    culled.nodes = batch.nodes;
    culled.lights = batch.lights;
    culled.textures = batch.textures;

    for (Renderer::Wall & w : batch.walls) {
    // Add any wall with a node in the frustrum
        const Renderer::Node & n1 = batch.nodes[w.nodeID1];
        if (isNodeIn2DFrustrum(ft, n1)) {
            culled.walls.append(w);
            continue;
        }

        const Renderer::Node & n2 = batch.nodes[w.nodeID2];
        if (isNodeIn2DFrustrum(ft, n2)) {
            culled.walls.append(w);
            continue;
        }

    // Add any wall crossing the frustrum
        if (!isSegmentIn2DFrustrum(ft, n1, n2)) continue;
        culled.walls.append(w);
    }

    return culled;
}


/*****************************************************************************/
bool Culler::isNodeIn2DFrustrum(const Frustrum2D & ft, const Renderer::Node & node)
{
    float nx = node.pos.x() - ft.origin.x();
    float nz = node.pos.z() - ft.origin.y();

    float d1 = nz * ft.f1.x() - nx * ft.f1.y();
    if (d1 < 0.0f) return false;

    float d2 = nz * ft.f2.x() - nx * ft.f2.y();
    if (d2 > 0.0f) return false;

    if (nx * nx + nz * nz > ft.far * ft.far) return false;
    return true;
}

bool Culler::isSegmentIn2DFrustrum(const Frustrum2D & ft, const Renderer::Node & n1, const Renderer::Node & n2)
{
    QVector2D v1(n1.pos.x() - ft.origin.x(), n1.pos.z() - ft.origin.y());
    QVector2D v2(n2.pos.x() - ft.origin.x(), n2.pos.z() - ft.origin.y());

    if (isSegmentCrossing2DRay(v1, v2, ft.f1, ft.far)) return true;
    return isSegmentCrossing2DRay(v1, v2, ft.f2, ft.far);
}

bool Culler::isSegmentCrossing2DRay(const QVector2D & v1, const QVector2D & v2, const QVector2D & dir, float far)
{
    QVector2D dv = v2 - v1;
    float d = dir.x() * dv.y() - dir.y() * dv.x();
    if (d == 0.0f) return false;

    float t = d * (v1.x() * dv.y() - v1.y() * dv.x());
    float s = d * (v1.x() * dir.y() - v1.y() * dir.x());
    float dd = d * d;

    if (t < 0.0f || t > far * dd) return false;
    return s >= 0.0f && s <= dd;
}
