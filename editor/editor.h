/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    editor model
*/

#ifndef EDITOR_H
#define EDITOR_H

#include "env.h"
#include "map.h"
#include "renderer.h"

#include <QVector2D>
#include <QVector3D>
#include <QList>
#include <QSet>

#include <functional>
#include <stdint.h>

typedef enum {
    EDIT_MODE_NODES = 0,
    EDIT_MODE_WALLS,
    EDIT_MODE_SUBMAPS,
    EDIT_MODE_DOORS,
    EDIT_MODE_LIFTS,
    EDIT_MODE_SPRITES,
    EDIT_MODE_LIGHTS,
    EDIT_MODE_SPEAKERS,
    EDIT_MODE_PATHS,
    EDIT_MODE_TAGS,
    EDIT_MODE_STAGE,
    EDIT_MODE_CONFIG,
} EDIT_MODES;

typedef enum {
    VIEW_TOP = 0,
    VIEW_SIDE,
    VIEW_FRONT,
    VIEW_3D,
} VIEW_MODES;

/*****************************************************************************/
constexpr int EDIT_UNSELECTED = -1;

constexpr int EDITOR_PICK_RADIUS = 6;     // in screen pixels

/*****************************************************************************/
class Editor
{
public:
    static constexpr int zoomLevelMax = 10;
    static constexpr int zoomLevelMin = -12;

    Editor();
    void init();
    void terminate();

    EDIT_MODES editMode;

    Viewpoint viewPoint;

    Env env;
    Map rootMap;
    Map * editedMap;

    int selectedNode;
    int selectedWall;
    int selectedSubmap;
    int selectedDoor;
    int selectedLift;
    int selectedSprite;
    int selectedLight;
    int selectedSpeaker;
    int selectedPath;
    uint16_t selectedTextureID;
    uint16_t selectedLayerID; ///< index in the map layers, LAYER_ID_NONE for none

    QList<uint16_t> copyNodeIDs;
    QList<Node> copyNodes;
    QList<Wall> copyWalls;
    QList<Door> copyDoors;
    QList<Lift> copyLifts;
    QList<Sprite> copySprites;
    QList<Light> copyLights;

    bool gridSnap;
    float gridSize;
    int zoomLevel;
    float scissorMinY;
    float scissorMaxY;
    float floorHeight;

    bool gravity;
    bool collisions;
    bool wallSelector;

    void selectAll();
    void deselect();
    void cut();
    void copy();
    /// \brief Paste into the current layer, nothing if it is locked
    void paste(VIEW_MODES mode, QVector2D pos);
    void align();
    void wallSplit(int parts);
    void nodeMerge();
    void nodeCollapse();
    void nudge(const QVector3D & dp);
    void rotate(float degrees);
    void flip(bool horizontal);
    void scale(const QVector3D & factor);

// Per-object operations.
    void nodeSelect(int nId);
    /// \brief Add a node to the current layer, false if it is locked
    bool nodeAdd(QVector3D pos, int & nId);
    void nodeDelete(int nId);
    void nodeSelectAll();
    void nodeDeselectAll();
    bool nodeFindInCircle(VIEW_MODES mode, QVector2D pos, int & nId);
    bool nodeFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & nId);

    void wallSelect(int wId);
    bool wallAdd(int n1, int n2, uint16_t texId, int & wId);
    void wallDelete(int wId);
    void wallSelectAll();
    void wallDeselectAll();
    bool wallFindInCircle(VIEW_MODES mode, QVector2D pos, int & wId);
    bool wallFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & wId);
    QVector2D wallAnchor(VIEW_MODES mode, const Wall & w) const;

    void submapSelect(int mId);
    bool submapAdd(int node, int & mId);
    void submapDelete(int mId);
    void submapSelectAll();
    void submapDeselectAll();
    bool submapFindInCircle(VIEW_MODES mode, QVector2D pos, int & mId);
    bool submapFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & mId);

    void doorSelect(int dId);
    bool doorAdd(int node, uint16_t texId, int & dId);
    void doorDelete(int dId);
    void doorSelectAll();
    void doorDeselectAll();
    bool doorFindInCircle(VIEW_MODES mode, QVector2D pos, int & dId);
    bool doorFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & dId);

    void liftSelect(int eId);
    bool liftAdd(int node, uint16_t texId, int & eId);
    void liftDelete(int eId);
    void liftSelectAll();
    void liftDeselectAll();
    bool liftFindInCircle(VIEW_MODES mode, QVector2D pos, int & eId);
    bool liftFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & eId);

    void spriteSelect(int sId);
    bool spriteAdd(int node, uint16_t texId, int & sId);
    void spriteDelete(int sId);
    void spriteSelectAll();
    void spriteDeselectAll();
    bool spriteFindInCircle(VIEW_MODES mode, QVector2D pos, int & bId);
    bool spriteFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & bId);

    void lightSelect(int lId);
    bool lightAdd(int node, int & lId);
    void lightDelete(int lId);
    void lightSelectAll();
    void lightDeselectAll();
    bool lightFindInCircle(VIEW_MODES mode, QVector2D pos, int & lId);
    bool lightFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & lId);

    void speakerSelect(int aId);
    bool speakerAdd(int node, int & aId);
    void speakerDelete(int aId);
    void speakerSelectAll();
    void speakerDeselectAll();
    bool speakerFindInCircle(VIEW_MODES mode, QVector2D pos, int & aId);
    bool speakerFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & aId);

    void pathSelect(int pId);
    bool pathAdd(int & pId);
    void pathDelete(int pId);
    void pathSelectAll();
    void pathDeselectAll();

    /// \brief Add a visible, unlocked layer, zId receives its index
    bool layerAdd(int & zId);
    /// \brief Delete an unlocked layer but keep its nodes
    void layerDelete(int zId);
    /// \brief Move the selected nodes to a layer, LAYER_ID_NONE to detach them
    void layerAttach(uint16_t layerID);
    /// \brief Select or deselect the contents of a layer, for the current edit mode
    void layerSelect(uint16_t layerID, bool select);

    void snapCoords(QVector2D & pos);

    /// \brief In a visible layer and within the height limits
    bool nodeVisible(const Node & n) const;
    /// \brief At least one node is visible
    bool wallVisible(const Wall & w) const;
    /// \brief False for LAYER_ID_NONE
    bool layerLocked(uint16_t layerID) const;
    /// \brief In a locked layer
    bool nodeLocked(const Node & n) const;
    /// \brief At least one node is locked
    bool wallLocked(const Wall & w) const;
    /// \brief Visible and not locked
    bool nodeSelectable(const Node & n) const;
    bool wallSelectable(const Wall & w) const;
    /// \brief Mark the hidden nodes, before each 3D pass
    void updateHidden();
    /// \brief Deselect the hidden and locked objects
    void filterSelection();

    float getZoom() const;
    float effectiveGridSize() const;

    static QVector2D to2D(VIEW_MODES mode, const QVector3D & pos);
    static QVector3D to3D(VIEW_MODES mode, const QVector2D & pos, const QVector3D & ref);

private:
    int findCopiedNodeID(uint16_t id);
    QSet<int> selectedNodeSet() const;
    QVector2D pivotOf(const QSet<int> & ids) const;

// Copy / paste / delete of the node-bound objects (door, lift, sprite, ...).
    template <typename T>
    void copyObjects(const QList<T> & items, QList<T> & dst);

    template <typename T>
    void pasteObjects(const QList<T> & src, QList<T> & dst, int nodeBase, int & selected);

    template <typename T>
    void deleteSelected(QList<T> & items);

// Visible and unlocked objects only
    template <typename T>
    void selectAllItems(QList<T> & items);

    template <typename T>
    void filterItems(QList<T> & items, int & selected);

    template <typename T, typename Container>
    bool findInCircle(
        VIEW_MODES mode,
        const QVector2D & pos,
        int & outId,
        const Container & items,
        std::function<int(const T&)> getNodeId,
        int selectedIndex);

    template <typename T, typename Container>
    bool findInRect(
        VIEW_MODES mode,
        const QVector2D & c1,
        const QVector2D & c2,
        int & outId,
        const Container & items,
        std::function<int(const T&)> getNodeId);
};

extern Editor editor;

#endif // EDITOR_H
