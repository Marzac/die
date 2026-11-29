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
    MAP_SAVE_ROOT = MAP_SAVE_ENVIRONMENT | MAP_SAVE_STRIP,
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
    QList<Staircase>  staircases;
    QList<Light>      lights;
    QList<Speaker>    speakers;
    QList<Path>       paths;
    Sun sun;
    Fog fog;
    Glowmap glowmap;
};

bool operator==(const MapState & a, const MapState & b);

/*****************************************************************************/
class Map
{
public:
    Map();

    void init();
    void terminate();

    /// \brief Animate the doors, the lifts and the lights, submaps included
    void update();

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

    /// \brief Trigger the actionable objects (doors, lifts) close to a position
    void performAction(const QVector3D & pos);

    void doorOpen(uint16_t dId);
    void doorClose(uint16_t dId);
    void doorShake(uint16_t dId);

    void liftStart(uint16_t eId);
    void liftStop(uint16_t eId);

    void speakerApplyFlags(uint16_t sId);

    /// \brief Recompute the cached wall geometry (dir, normal, length)
    void computeAllWalls();
    void computeWall(uint16_t wId);

    QString getRelativePath(const QString & subMapPath);
    QString resolveRelativePath(const QString & subMapPath);

// Object lookups, by tag name and by object name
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

    void setTextures(const QImage & strip);

// World placement: identity for a root map, set by the parent's passSubmaps() for a submap
    QVector3D origin;
    float pan; ///< rotation around Y, in degrees
    float scale;

    QString path;
    QImage textures;
    std::vector<uint32_t> mipmaps;  ///< textures with their mipmap levels
    Texture textureLayout{};        ///< mipmaps layout, pixels unset
    Sun sun;
    Fog fog;
    Glowmap glowmap;
    QList<Node> nodes;
    QList<Wall> walls;
    QList<Submap> submaps;
    QList<Door> doors;
    QList<Lift> lifts;
    QList<Sprite> sprites;
    QList<Staircase> staircases;
    QList<Light> lights;
    QList<Speaker> speakers;
    QList<Path> paths;

    QList<Map> maps;
    QList<QSpatialSound *> sounds;

private:
    void clearObjects();
    void resetEnvironment();

    int passOwn(Batch & batch, const QVector3D & camPos, uint16_t contents, int parentTexture);
    void passSubmapsTextured(Batch & batch, const QVector3D & camPos, uint16_t contents, int texture);
    void passWalls(Batch & batch, int texture);
    void passDoors(Batch & batch, int texture);
    void passLifts(Batch & batch, int texture);
    void passSprites(Batch & batch, int texture, const QVector3D & camPos);
    void passStaircases(Batch & batch, int texture);
    void passLights(Batch & batch, uint16_t contents);

    void updateAllDoors();
    void updateAllLifts();
    void updateAllLights();

    bool loadSubmaps();
    bool loadSounds();

// Geometry & parsing utilities
    QVector3D getAbsCoords(const QVector3D & pos) const;
    static uint16_t textureMaxId(const Batch & batch, int texture);
    static QVector3D rotateAroundY(const QVector3D & v, float angle);
    static QVector2D rotateAroundY(const QVector2D & v, float angle);
    static void skipLine(FILE * file);
};

#endif // MAP_H
