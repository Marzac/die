/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    map model
*/

#ifndef MAP_H
#define MAP_H

#include "mapobjects_eq.h"
#include "batch.h"
#include "env.h"
#include "primitives.h"

#include <QList>
#include <QVector3D>
#include <QImage>

#include <vector>
#include <stdio.h>
#include <stdint.h>

class QSpatialSound;

/*****************************************************************************/
/// \brief Optional sections of a saved map
typedef enum : uint16_t {
    MAP_SAVE_ENVIRONMENT = 0x0001, ///< sun, fog, glow map
    MAP_SAVE_STRIP = 0x0002, ///< texture strip, else a submap uses its parent's
    MAP_SAVE_ROOT = MAP_SAVE_ENVIRONMENT | MAP_SAVE_STRIP, ///< everything, for a map played on its own
} MAP_SAVE_FLAGS;

/*****************************************************************************/
/**
    \brief Snapshot of the persistent map data, used for the undo history
*/
struct MapState {
    QList<Node>       nodes;
    QList<Wall>       walls;
    QList<Submap>     submaps;
    QList<Door>       doors;
    QList<Lift>       lifts;
    QList<Sprite>     sprites;
    QList<Light>      lights;
    QList<Speaker>    speakers;
    QList<Path>       paths;
    Sun sun;
    Fog fog;
    Glowmap glowmap;
};

/// \brief Same objects and environment, to skip the undo steps that change nothing
bool operator==(const MapState & a, const MapState & b);

/*****************************************************************************/
/**
    \brief A map file and its objects, in map space
    A map nests its submaps as Maps of their own (maps, one per entry in submaps):
    pass() and passSubmaps() place everything in world space through origin, pan and scale.
*/
class Map
{
public:
    /// \brief Empty map, identity placement, default environment
    Map();

    /// \brief Empty the map: default texture strip, no objects, default environment
    void init();
    /// \brief Release the objects and the submaps
    void terminate();

    /// \brief Animate the doors, the lifts and the lights, submaps included
    /// \param dt duration of the frame in seconds
    void update(float dt);

    /**
        \brief Save the map to a file
        \param filename path of the map file
        \param flags optional sections to write, see MAP_SAVE_FLAGS
        \return true on success, false when the file cannot be opened
    */
    bool save(const QString & filename, uint16_t flags);

    /**
        \brief Load the map, then its submaps, sounds and textures
        \param filename path of the map file
        \return true on success
    */
    bool load(const QString & filename);

    /**
        \brief Load a map file and nest it as a submap
        \param nodeID node anchoring the submap
        \param filename absolute, or relative to this map's file
        \param name submap name, may be empty
        \param pan rotation around Y, in degrees
        \param scale applied to the whole submap
        \return the submap index, -1 when the file cannot be loaded
    */
    int submapAdd(uint16_t nodeID, const QString & filename, const char * name, float pan, float scale);

    /// \brief Remove a submap, the following ones shift down by one index
    void submapRemove(int index);

    /**
        \brief Append this map's own objects to a batch, in world space (its submaps excluded)
        \param batch filled by the call, never cleared
        \param camPos for the sprites facing the camera
        \param contents what to pass, see PASS_CONTENTS
    */
    void pass(Batch & batch, const QVector3D & camPos, uint16_t contents);

    /**
        \brief Append the objects of the submaps to a batch, all levels down, see pass()
        \note sets each submap's origin, pan and scale to its world placement
    */
    void passSubmaps(Batch & batch, const QVector3D & camPos, uint16_t contents);

    /// \brief Pass everything, submaps included, as the renderer's only batch
    void pass(const QVector3D & camPos);

    /**
        \brief Act on the closest object within reach of a position, in the submaps too
        The closest door opens, closes, or shakes when locked; with no door in reach,
        the closest triggered speaker plays, or stops when it toggles.
    */
    void performAction(const QVector3D & pos);

    /// \brief Start opening a door, with its sound
    void doorOpen(uint16_t dId);
    /// \brief Start closing a door, its sound plays once closed
    void doorClose(uint16_t dId);
    /// \brief Rattle a door in place
    void doorShake(uint16_t dId);

    /// \brief Start a lift towards its other end, or resume a halted one
    void liftStart(uint16_t eId);
    /// \brief Halt a lift where it is, when haltable
    void liftStop(uint16_t eId);

    /// \brief Copy a speaker's position, volume, size, pan and flags to its sound
    void speakerApplyFlags(uint16_t sId);

    /// \brief Recompute the cached wall geometry (dir, normal, length)
    void computeAllWalls();
    /// \brief Same, for one wall
    void computeWall(uint16_t wId);

    /// \brief Path of a file relative to this map's folder, as saved in the map
    QString getRelativePath(const QString & subMapPath);
    /// \brief Absolute path of a file saved relative to this map's folder
    QString resolveRelativePath(const QString & subMapPath);

// Object lookups, in this map only (not its submaps)
// By tag: all the objects with the tag, none for an unknown tag
// By name: index of the first object with the name, -1 if none
    QList<Node>    findNodesByTag(const char * tagName) const;
    QList<Submap>  findSubmapsByTag(const char * tagName) const;
    QList<Door>    findDoorsByTag(const char * tagName) const;
    QList<Lift>    findLiftsByTag(const char * tagName) const;
    QList<Sprite>  findSpritesByTag(const char * tagName) const;
    QList<Light>   findLightsByTag(const char * tagName) const;
    QList<Speaker> findSpeakersByTag(const char * tagName) const;
    QList<Path>    findPathsByTag(const char * tagName) const;

    int findSubmapByName(const char * name) const;
    int findDoorByName(const char * name) const;
    int findLiftByName(const char * name) const;
    int findSpriteByName(const char * name) const;
    int findSpeakerByName(const char * name) const;
    int findPathByName(const char * name) const;

    /// \brief Snapshot the persistent map data (see MapState)
    MapState captureState() const;

    /// \brief Restore a snapshot of the map data
    void restoreState(const MapState & state);

    /// \brief Use a texture strip: normalized, then mipmapped
    void setTextures(const QImage & strip);

// World placement: identity for a root map, set by the parent's passSubmaps() for a submap
    QVector3D origin;
    float pan; ///< rotation around Y, in degrees
    float scale; ///< uniform, on the whole map

    QString path; ///< file the map was loaded from, the relative paths start from its folder
    QImage textures; ///< texture strip, normalized
    std::vector<uint32_t> mipmaps; ///< textures with their mipmap levels
    Texture textureLayout{}; ///< mipmaps layout, pixels unset
    Sun sun; ///< environment, used when the map is the root
    Fog fog; ///< same
    Glowmap glowmap; ///< same

// Objects, in map space
    QList<Node> nodes;
    QList<Wall> walls;
    QList<Submap> submaps; ///< nested map files and their anchors
    QList<Door> doors;
    QList<Lift> lifts;
    QList<Sprite> sprites;
    QList<Light> lights;
    QList<Speaker> speakers;
    QList<Path> paths;

    QList<Map> maps; ///< loaded submaps, one per entry in submaps
    QList<QSpatialSound *> sounds; ///< one per speaker, null when the sound cannot be loaded

private:
    /// \brief Remove all the objects and the submaps
    void clearObjects();
    /// \brief Default sun, fog and glow map
    void resetEnvironment();

// Passes into a batch
    /// \brief This map's objects, with its strip or the parent's one, returns the texture used
    int passOwn(Batch & batch, const QVector3D & camPos, uint16_t contents, int parentTexture);
    /// \brief Place the submaps and pass them, all levels down
    /// \param texture strip for the submaps without one of their own
    void passSubmapsTextured(Batch & batch, const QVector3D & camPos, uint16_t contents, int texture);
    void passWalls(Batch & batch, int texture);
    void passDoors(Batch & batch, int texture);
    void passLifts(Batch & batch, int texture);
    void passSprites(Batch & batch, int texture, const QVector3D & camPos);
    void passLights(Batch & batch, uint16_t contents);

// Animations, dt in seconds
    void updateAllDoors(float dt);
    void updateAllLifts(float dt);
    void updateAllLights(float dt);

    /// \brief Set a speaker's sound position and rotation, in world space
    void speakerPlace(uint16_t sId);

    /// \brief Load the submap files, false if one fails (the others still load)
    bool loadSubmaps();
    /// \brief Load the speaker sounds, false if one fails (the others still load)
    bool loadSounds();

// Geometry & parsing utilities
    /// \brief Map space to world space, through origin, pan and scale
    QVector3D getAbsCoords(const QVector3D & pos) const;
    /// \brief Highest texture index in a batch texture strip, 0 if none
    static uint16_t textureMaxId(const Batch & batch, int texture);
    /// \brief Rotation around Y, angle in degrees
    static QVector3D rotateAroundY(const QVector3D & v, float angle);
    /// \brief Same, on (X, Z)
    static QVector2D rotateAroundY(const QVector2D & v, float angle);
    /// \brief Read up to the end of the line
    static void skipLine(FILE * file);
};

#endif // MAP_H
