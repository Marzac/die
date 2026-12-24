/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    map objects
*/

#ifndef MAPOBJECTS_H
#define MAPOBJECTS_H

#include <QVector3D>
#include <stdint.h>
#include "easings.h"

static constexpr int OBJECT_NAME_MAX = 31; ///< characters, without the terminator
static constexpr int OBJECT_PATH_MAX = 127; ///< same
static constexpr int PATH_NODES_MAX = 24; ///< nodes per path
static constexpr uint16_t LAYER_ID_NONE = 0xFFFF; ///< node without a layer

/*****************************************************************************/
/// \brief Node flags
typedef enum : uint16_t {
    NODE_FLAG_FREE          = 0x0000,
    NODE_FLAG_USED          = 0x0001,
} NODE_FLAGS;

/**
    \brief Reference a 3D position used by map objects
*/
typedef struct {
    QVector3D pos; ///< in map space
    uint16_t flags; ///< NODE_FLAGS
    uint16_t tag; ///< tag index, 0 for none
    float metaA; ///< generic per-node metadata
    float metaB; ///< generic per-node metadata
    float metaC; ///< generic per-node metadata
    uint16_t layerID; ///< index in the map layers, LAYER_ID_NONE for none
    bool selected; ///< in the editor
    bool hidden; ///< in the editor, not passed to the renderer
} Node;

/*****************************************************************************/
/// \brief Surface flags
typedef enum : uint16_t {
    SURFACE_FLAG_REGULAR    = 0x0000,
    SURFACE_FLAG_ALPHA      = 0x0004, ///< alpha masked, see-through
    SURFACE_FLAG_NO_ENV_LIGHT = 0x0008,     ///< legacy (V1.3 and older): ambient + ray, split on load
    SURFACE_FLAG_NO_GLOW    = 0x0010,       ///< ignore the local / dynamic lights (glowmap)
    SURFACE_FLAG_NO_FOG     = 0x0020, ///< ignore the distance fog
    SURFACE_FLAG_NO_BLEED   = 0x0040,       ///< no light bleed: keeps the colors saturated
    SURFACE_FLAG_NO_AMBIENT = 0x0080,       ///< ignore the sun ambient light
    SURFACE_FLAG_NO_RAY     = 0x0100,       ///< ignore the sun ray light
    SURFACE_FLAG_NO_AO      = 0x0200,       ///< no ambient occlusion
} SURFACE_FLAGS;
// NO_AMBIENT | NO_RAY | NO_GLOW together = fullbright: the texels are drawn as is (no bleed, no AO)

/**
    \brief Texture mapping of one face of a map object
*/
typedef struct {
    uint16_t id; ///< texture index in the strip
    float scaleX; ///< texture scale, horizontal
    float scaleY; ///< same, vertical
    float shiftX; ///< texture offset, horizontal
    float shiftY; ///< same, vertical
    uint16_t flags; ///< SURFACE_FLAGS
} Surface;

/*****************************************************************************/
/// \brief Wall faces
typedef enum : uint16_t {
    WALL_SURFACE_FRONT = 0,
    WALL_SURFACE_BACK,
    WALL_SURFACE_FLOOR,
    WALL_SURFACE_CEILING,
    WALL_SURFACES_COUNT,
} WALL_SURFACES;

/// \brief Wall flags
typedef enum : uint16_t {
    WALL_FLAG_FREE          = 0x0000,
    WALL_FLAG_INVISIBLE     = 0x0001, ///< not drawn
    WALL_FLAG_BACKCULLED    = 0x0002, ///< back side not drawn
    WALL_FLAG_NO_SHADOW     = 0x0008, ///< casts no ambient occlusion
    WALL_FLAG_FLOOR_FRONT   = 0x0010, ///< floor on the front side
    WALL_FLAG_FLOOR_BACK    = 0x0020, ///< floor on the back side
    WALL_FLAG_CEILING_FRONT = 0x0040, ///< ceiling on the front side
    WALL_FLAG_CEILING_BACK  = 0x0080, ///< ceiling on the back side
    WALL_FLAG_HIGHLIGHTED   = 0x1000, ///< selected in the editor
} WALL_FLAGS;

/**
    \brief Vertical wall between two nodes, with floor / ceiling extensions
*/
typedef struct {
    uint16_t nodeID1; ///< start node
    uint16_t nodeID2; ///< end node
    float height;           ///< at the taller end
    float slant;            ///< top rise from node 1 to node 2, in [-height, height]

    float floorFrontDrop; ///< floor slope away from the wall, in 1/8 per unit
    float floorBackDrop; ///< same, back side
    float ceilingFrontDrop; ///< same, front ceiling
    float ceilingBackDrop; ///< same, back ceiling

    QVector2D dir;          ///< computed geometry, see Map::computeWall()
    QVector2D normal;       ///< computed geometry, see Map::computeWall()
    float length;           ///< computed geometry, see Map::computeWall()

    Surface surfaces[WALL_SURFACES_COUNT]; ///< indexed by WALL_SURFACES
    uint16_t flags; ///< WALL_FLAGS
    bool selected; ///< in the editor
} Wall;

/// \brief Wall height above node 1
inline float wallHeight1(const Wall & w) {return w.height - qMax(w.slant, 0.0f);}
/// \brief Wall height above node 2
inline float wallHeight2(const Wall & w) {return w.height + qMin(w.slant, 0.0f);}

/*****************************************************************************/
/**
    \brief Nested map instance, loaded from a separate file
*/
typedef struct {
    uint16_t nodeID; ///< anchor node
    char name[OBJECT_NAME_MAX + 1];
    char path[OBJECT_PATH_MAX + 1]; ///< map file, relative to the parent's folder

    float pan; ///< rotation around Y, in degrees
    float scale; ///< uniform

    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags;
    bool selected; ///< in the editor
} Submap;

/*****************************************************************************/
/// \brief Door movements (only the pivot is implemented)
typedef enum : uint16_t {
    DOOR_MODE_PIVOT = 0,
    DOOR_MODE_LATERAL,
    DOOR_MODE_VERTICAL,

    DOOR_MODES_COUNT,
} DOOR_MODES;

/// \brief Door faces
typedef enum : uint16_t {
    DOOR_SURFACE_FRONT = 0,
    DOOR_SURFACE_BACK,
    DOOR_SURFACE_SIDE,

    DOOR_SURFACES_COUNT,
} DOOR_SURFACES;

/// \brief Door flags
typedef enum : uint16_t {
    DOOR_FLAG_FREE          = 0x0000,
    DOOR_FLAG_OPENING       = 0x1000, ///< state
    DOOR_FLAG_CLOSING       = 0x2000, ///< state
    DOOR_FLAG_SHAKING       = 0x4000, ///< state
    DOOR_FLAG_LOCKED        = 0x8000, ///< shakes instead of opening
} DOOR_FLAGS;

/**
    \brief Animated door (pivot, lateral or vertical)
*/
typedef struct {
    uint16_t nodeID; ///< hinge node
    char name[OBJECT_NAME_MAX + 1];

    float width; ///< in world units
    float height; ///< same
    float thick; ///< same
    float angle; ///< closed pan, in degrees
    float swing; ///< opening angle, in degrees
    float time; ///< opening duration, in seconds
    uint16_t mode;          ///< one of DOOR_MODES
    uint16_t easing;        ///< one of EASING_TYPES

    float pan;              ///< animation state (0.0 closed .. 1.0 open)
    float shake;            ///< animation state

    Surface surfaces[DOOR_SURFACES_COUNT]; ///< indexed by DOOR_SURFACES
    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags; ///< DOOR_FLAGS
    bool selected; ///< in the editor
} Door;

/*****************************************************************************/
/// \brief Lift movements
typedef enum : uint16_t {
    LIFT_MODE_Y_AXIS = 0,
    LIFT_MODE_X_AXIS,
    LIFT_MODE_Z_AXIS,
    LIFT_MODE_PATH, ///< not implemented
    LIFT_MODE_LOOP, ///< not implemented
    LIFT_MODES_COUNT,
} LIFT_MODES;

/// \brief Lift faces
typedef enum : uint16_t {
    LIFT_SURFACE_TOP = 0,
    LIFT_SURFACE_BOTTOM,
    LIFT_SURFACE_SIDES,
    LIFT_SURFACES_COUNT,
} LIFT_SURFACES;

/// \brief Lift flags
typedef enum : uint16_t {
    LIFT_FLAG_FREE       = 0x0000,
    LIFT_FLAG_HALTABLE   = 0x0010, ///< liftStop() halts it
    LIFT_FLAG_CONTINUOUS = 0x0020, ///< goes back and forth
    LIFT_FLAG_RETURN     = 0x0040, ///< one round trip
    LIFT_FLAG_GOING      = 0x0100, ///< state
    LIFT_FLAG_RETURNING  = 0x0200, ///< state
    LIFT_FLAG_HALTED     = 0x0400, ///< state
    LIFT_FLAG_LOCKED     = 0x8000, ///< editor only, not enforced
} LIFT_FLAGS;

/**
    \brief Animated moving platform
*/
typedef struct {
    uint16_t nodeID; ///< center node, at rest
    char name[OBJECT_NAME_MAX + 1];

    float width; ///< along X, in world units
    float length; ///< along Z, same
    float thick; ///< same
    float travel; ///< distance, same
    float time; ///< travel duration, in seconds
    uint16_t mode;          ///< one of LIFT_MODES
    uint16_t easing;        ///< one of EASING_TYPES

    float pan;              ///< animation state (0.0 .. 1.0 along the travel)

    Surface surfaces[LIFT_SURFACES_COUNT]; ///< indexed by LIFT_SURFACES
    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags; ///< LIFT_FLAGS
    bool selected; ///< in the editor
} Lift;

/*****************************************************************************/
/// \brief Sprite flags
typedef enum : uint16_t {
    SPRITE_FLAG_FREE        = 0x0000,
    SPRITE_FLAG_INVISIBLE   = 0x0001, ///< not passed
    SPRITE_FLAG_BACKCULLED  = 0x0002, ///< back side not drawn
    SPRITE_FLAG_AUTOPAN     = 0x0010, ///< faces the camera
    SPRITE_FLAG_SHADOWS     = 0x0020, ///< casts ambient occlusion
} SPRITE_FLAGS;

/**
    \brief Textured quad standing at a node
*/
typedef struct {
    uint16_t nodeID; ///< bottom center node
    char name[OBJECT_NAME_MAX + 1];

    float width; ///< in world units
    float height; ///< same
    float pan; ///< in degrees, unless autopanned
    Surface surface;

    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags; ///< SPRITE_FLAGS
    bool selected; ///< in the editor
} Sprite;

/*****************************************************************************/
/// \brief Light animations
typedef enum : uint16_t {
    LIGHT_ANIM_COLOR_A = 0, ///< still, color A
    LIGHT_ANIM_COLOR_B, ///< still, color B
    LIGHT_ANIM_CYCLE, ///< smooth A to B and back
    LIGHT_ANIM_PULSE, ///< A then B, half a period each
    LIGHT_ANIM_FLASH,
    LIGHT_ANIM_FLICKER,
} LIGHT_ANIMS;

/// \brief Light flags
typedef enum : uint16_t {
    LIGHT_FLAG_FREE     = 0x0000,
    LIGHT_FLAG_ENABLE   = 0x0002, ///< lit and animated
} LIGHT_FLAGS;

/**
    \brief Animated point light bound to a node
*/
typedef struct {
    uint16_t nodeID; ///< position node

    uint32_t colorA; ///< packed RGB
    uint32_t colorB; ///< same
    float strength; ///< intensity
    float falloff; ///< reach radius, in world units
    float speed; ///< animation speed, squared into the rate
    uint16_t anim;          ///< one of LIGHT_ANIMS

    uint32_t color;         ///< animation state, interpolated every frame
    float phase;            ///< animation state

    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags; ///< LIGHT_FLAGS
    bool selected; ///< in the editor
} Light;

/*****************************************************************************/
/// \brief Speaker flags
typedef enum : uint16_t {
    SPEAKER_FLAG_FREE      = 0x0000,
    SPEAKER_FLAG_AUTOPLAY  = 0x0001, ///< plays on load
    SPEAKER_FLAG_TRIGGER   = 0x0002, ///< plays on performAction()
    SPEAKER_FLAG_TOGGLE    = 0x0004, ///< a trigger stops it when playing
    SPEAKER_FLAG_LOOP      = 0x0008, ///< loops forever
    SPEAKER_FLAG_OMNI      = 0x0010, ///< no directivity
    SPEAKER_FLAG_PLAYING   = 0x1000, ///< state
} SPEAKER_FLAGS;

/**
    \brief Spatial sound source bound to a node
*/
typedef struct {
    uint16_t nodeID; ///< position node
    char name[OBJECT_NAME_MAX + 1];
    char path[OBJECT_PATH_MAX + 1]; ///< sound file, relative to the map's folder

    float volume;
    float size; ///< source size, in world units
    float pan; ///< facing, in degrees

    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags; ///< SPEAKER_FLAGS
    bool selected; ///< in the editor
} Speaker;

/*****************************************************************************/
/**
    \brief Sequence of nodes used as waypoints
*/
typedef struct {
    uint16_t nodes[PATH_NODES_MAX]; ///< waypoint node indices, in order
    uint16_t nodesCount; ///< used in nodes

    char name[OBJECT_NAME_MAX + 1];

    float pan; ///< in degrees

    uint16_t tag; ///< tag index, 0 for none
    uint16_t flags;
    bool selected; ///< in the editor
} Path;

/*****************************************************************************/
/// \brief Layer flags
typedef enum : uint16_t {
    LAYER_FLAG_DEFAULT     = 0x0000,
    LAYER_FLAG_VISIBLE     = 0x0001, ///< nodes shown in the editor
    LAYER_FLAG_LOCKED      = 0x0002, ///< nodes protected from editing
} LAYER_FLAGS;

/**
    \brief Named group of nodes to facilitate editing, see Node::layerID
*/
typedef struct {
    char name[OBJECT_NAME_MAX + 1];
    uint16_t flags; ///< LAYER_FLAGS
} Layer;

#endif // MAPOBJECTS_H
