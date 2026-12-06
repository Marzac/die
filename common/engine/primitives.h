/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    graphic primitives and shared constants
*/

#ifndef PRIMITIVES_H
#define PRIMITIVES_H

    #include <QVector2D>
    #include <QVector3D>
    #include <stdint.h>

    constexpr float D2R = 3.14159265f / 180.0f; ///< degrees to radians
    constexpr float R2D = 180.0f / 3.14159265f; ///< radians to degrees
    constexpr float MTU = 8.0f; ///< world units per meter

    /// \brief Perspective camera
    typedef struct {
        QVector3D pos; ///< in world space
        QVector3D offset; ///< added to pos
        float pan;          ///< rotation about the Y axis, in degrees
        float tilt;         ///< rotation about the XZ axis, in degrees
    } Viewpoint;

    /// \brief Orthographic camera of the animator
    typedef struct {
        float pan;          ///< rotation about the Y axis, in degrees
        float diameter;     ///< cylinder diameter / camera Z distance
        float y;            ///< vertical offset
    } ViewpointOrtho;

    constexpr int TEXTURE_LEVELS_MAX = 16; ///< mipmap levels, level 0 included
    constexpr uint32_t TEXTURE_KEY_COLOR = 0xFFFF00FF;  ///< reserved for masked texels

    /// \brief Texture strip: square textures stacked, then their mipmap levels
    typedef struct {
        uint32_t * pixels; ///< not owned
        uint16_t size; ///< texture side, in pixels (power of two)
        uint16_t count; ///< textures in the strip
        uint16_t mask; ///< size - 1
        uint16_t mmLevels;  ///< mipmap levels, level 0 included
        uint32_t block; ///< pixels per texture, size * size
        uint32_t mmOffsets[TEXTURE_LEVELS_MAX];    ///< pixel offset of each mipmap level
    } Texture;

    /// \brief Screen space quad, for the drawer
    typedef struct {
        float xs[4]; ///< vertex columns, in pixels
        float ys[4]; ///< vertex rows, in pixels
        float us[4]; ///< vertex u, 0.0 .. 1.0 spans one texture
        float vs[4]; ///< vertex v, same
        uint16_t surfaceId; ///< texture index
    }Quad;

    /// \brief Same, triangle
    typedef struct {
        float xs[3];
        float ys[3];
        float us[3];
        float vs[3];
        uint16_t surfaceId;
    }Triangle;

#endif
