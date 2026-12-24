/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    editor model
*/

#include "editor.h"

#include "audio.h"
#include "renderer.h"

#include <QSet>

#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

Editor editor;

/*****************************************************************************/
Editor::Editor() :
    editedMap(&rootMap)
{
}

/*****************************************************************************/
void Editor::init()
{
    env.init();

    editedMap = &rootMap;
    editedMap->init();
    editedMap->load("lastmap.map");
    env.sun = editedMap->sun;
    env.fog = editedMap->fog;
    env.glowmap = editedMap->glowmap;

    editMode = EDIT_MODE_NODES;

    deselect();
    selectedTextureID = 0;
    selectedLayerID = LAYER_ID_NONE;

    gridSnap = true;
    gridSize = 8.0f;

    zoomLevel = 1;
    scissorMinY = -16384.0f;
    scissorMaxY = 16384.0f;
    floorHeight = 0.0f;

    gravity = false;
    collisions = false;
    wallSelector = true;
}

void Editor::terminate()
{
    editedMap->sun = env.sun;
    editedMap->fog = env.fog;
    editedMap->glowmap = env.glowmap;
    editedMap->save("lastmap.map", MAP_SAVE_ROOT);
    editedMap->terminate();
    env.terminate();
}

/*****************************************************************************/
void Editor::selectAll()
{
    switch(editMode) {
        case EDIT_MODE_NODES:
        case EDIT_MODE_PATHS:
            nodeSelectAll();
            break;
        case EDIT_MODE_WALLS: wallSelectAll(); break;
        case EDIT_MODE_SUBMAPS: submapSelectAll(); break;
        case EDIT_MODE_DOORS: doorSelectAll(); break;
        case EDIT_MODE_LIFTS: liftSelectAll(); break;
        case EDIT_MODE_SPRITES: spriteSelectAll(); break;
        case EDIT_MODE_LIGHTS: lightSelectAll(); break;
        case EDIT_MODE_SPEAKERS: speakerSelectAll(); break;
        default: break;
    }
}

void Editor::deselect()
{
    selectedNode = EDIT_UNSELECTED;
    selectedWall = EDIT_UNSELECTED;
    selectedSubmap = EDIT_UNSELECTED;
    selectedDoor = EDIT_UNSELECTED;
    selectedLift = EDIT_UNSELECTED;
    selectedSprite = EDIT_UNSELECTED;
    selectedLight = EDIT_UNSELECTED;
    selectedSpeaker = EDIT_UNSELECTED;
    selectedPath = EDIT_UNSELECTED;

    nodeDeselectAll();
    wallDeselectAll();
    submapDeselectAll();
    doorDeselectAll();
    liftDeselectAll();
    spriteDeselectAll();
    lightDeselectAll();
    speakerDeselectAll();
    pathDeselectAll();
}

/*****************************************************************************/
void Editor::cut()
{
    QList<int> cutNodes;
    for (int i = 0; i < editedMap->nodes.count(); i++)
        if (editedMap->nodes[i].selected) cutNodes.append(i);

    copy();

// Remove the copied walls and objects
    deleteSelected(editedMap->walls);
    deleteSelected(editedMap->doors);
    deleteSelected(editedMap->lifts);
    deleteSelected(editedMap->sprites);
    deleteSelected(editedMap->lights);

// Remove the nodes the user selected
    for (int k = cutNodes.count() - 1; k >= 0; k--)
        nodeDelete(cutNodes[k]);

    deselect();
}

void Editor::copy()
{
    copyWalls.clear();
    for (Wall & w: editedMap->walls) {
        if (!w.selected) continue;
        editedMap->nodes[w.nodeID1].selected = true;
        editedMap->nodes[w.nodeID2].selected = true;
        copyWalls.append(w);
    }

    copyObjects(editedMap->doors, copyDoors);
    copyObjects(editedMap->lifts, copyLifts);
    copyObjects(editedMap->sprites, copySprites);
    copyObjects(editedMap->lights, copyLights);

    copyNodeIDs.clear();
    copyNodes.clear();
    for (int i = 0; i < editedMap->nodes.count(); i++) {
        Node & n = editedMap->nodes[i];
        if (!n.selected) continue;
        copyNodeIDs.append(i);
        copyNodes.append(n);
    }
}

void Editor::paste(VIEW_MODES mode, QVector2D pos)
{
// No pasting into a locked layer
    for (const Node & n : copyNodes)
        if (nodeLocked(n)) return;

    deselect();

    int nodeBase = editedMap->nodes.count();
    if (!copyWalls.isEmpty()) {
        for (Wall w: copyWalls) {
            int wnID1 = findCopiedNodeID(w.nodeID1);
            int wnID2 = findCopiedNodeID(w.nodeID2);
            if (wnID1 < 0 || wnID2 < 0) continue;
            w.nodeID1 = nodeBase + wnID1;
            w.nodeID2 = nodeBase + wnID2;
            w.selected = true;
            editedMap->walls.append(w);
        }
        selectedWall = editedMap->walls.count() - 1;
    }else selectedWall = -1;

    if (!copyNodes.isEmpty()) {
    // Center the copied data's bounding box on the (grid-snapped) cursor.
        QVector3D bbMin = copyNodes.first().pos;
        QVector3D bbMax = bbMin;
        for (const Node & n: copyNodes) {
            bbMin.setX(std::min(bbMin.x(), n.pos.x()));
            bbMin.setY(std::min(bbMin.y(), n.pos.y()));
            bbMin.setZ(std::min(bbMin.z(), n.pos.z()));
            bbMax.setX(std::max(bbMax.x(), n.pos.x()));
            bbMax.setY(std::max(bbMax.y(), n.pos.y()));
            bbMax.setZ(std::max(bbMax.z(), n.pos.z()));
        }
        QVector3D center = (bbMin + bbMax) * 0.5f;
        QVector3D ref = to3D(mode, pos, center);
        QVector3D dp = ref - center;
        if (mode == VIEW_TOP) dp.setY(floorHeight);
        for (Node n: copyNodes) {
            n.selected = true;
            n.pos += dp;
        // The layer may be gone since the copy
            if (n.layerID >= editedMap->layers.count()) n.layerID = LAYER_ID_NONE;
            editedMap->nodes.append(n);
        }
        selectedNode = editedMap->nodes.count() - 1;
    }else selectedNode = -1;

// Node-bound objects, remapped onto the freshly pasted nodes
    pasteObjects(copyDoors, editedMap->doors, nodeBase, selectedDoor);
    pasteObjects(copyLifts, editedMap->lifts, nodeBase, selectedLift);
    pasteObjects(copySprites, editedMap->sprites, nodeBase, selectedSprite);
    pasteObjects(copyLights, editedMap->lights, nodeBase, selectedLight);
}

int Editor::findCopiedNodeID(uint16_t id)
{
    for (int i = 0; i < copyNodeIDs.count(); i++)
        if (copyNodeIDs[i] == id) return i;
    return -1;
}

/*****************************************************************************/
template <typename T>
void Editor::copyObjects(const QList<T> & items, QList<T> & dst)
{
    dst.clear();
    for (const T & item : items) {
        if (!item.selected) continue;
        editedMap->nodes[item.nodeID].selected = true;
        dst.append(item);
    }
}

template <typename T>
void Editor::pasteObjects(const QList<T> & src, QList<T> & dst, int nodeBase, int & selected)
{
    selected = -1;
    for (T item : src) {
        int idx = findCopiedNodeID(item.nodeID);
        if (idx < 0) continue;
        item.nodeID = nodeBase + idx;
        item.selected = true;
        dst.append(item);
        selected = dst.count() - 1;
    }
}

template <typename T>
void Editor::selectAllItems(QList<T> & items)
{
    for (T & item : items)
        item.selected = nodeSelectable(editedMap->nodes[item.nodeID]);
}

template <typename T>
void Editor::filterItems(QList<T> & items, int & selected)
{
    for (int i = 0; i < items.count(); i++) {
        if (nodeSelectable(editedMap->nodes[items[i].nodeID])) continue;
        items[i].selected = false;
        if (selected == i) selected = EDIT_UNSELECTED;
    }
}

template <typename T>
void Editor::deleteSelected(QList<T> & items)
{
    for (int i = 0; i < items.count(); i++) {
        if (!items[i].selected) continue;
        items.removeAt(i--);
    }
}

/*****************************************************************************/
void Editor::align()
{
    float gs = effectiveGridSize();
    for (Node & n : editedMap->nodes) {
        if (!n.selected) continue;
        n.pos.setX(roundf(n.pos.x() / gs) * gs);
        n.pos.setY(roundf(n.pos.y() / gs) * gs);
        n.pos.setZ(roundf(n.pos.z() / gs) * gs);
    }
}

/*****************************************************************************/
void Editor::wallSplit(int parts)
{
    QList<Node> & nodes = editedMap->nodes;
    QList<Wall> & walls = editedMap->walls;

    int count = walls.count();
    for (int i = 0; i < count; i++) {
        if (!walls[i].selected) continue;
        Wall src = walls[i];
        QVector3D p1 = nodes[src.nodeID1].pos;
        QVector3D p2 = nodes[src.nodeID2].pos;
        float length = QVector2D(p2.x() - p1.x(), p2.z() - p1.z()).length();

    // Original wall keeps n1 and ends on the first new node
        int prev = src.nodeID1;
        for (int k = 1; k <= parts; k++) {
            int next = src.nodeID2;
            if (k < parts) {
                Node n = nodes[src.nodeID1];
                n.pos = p1 + (p2 - p1) * (float(k) / parts);
                n.selected = false;
                nodes.append(n);
                next = nodes.count() - 1;
            }
        // Each piece keeps its part of the top edge
            float h1 = wallHeight1(src) + src.slant * float(k - 1) / parts;
            float h2 = wallHeight1(src) + src.slant * float(k) / parts;
            if (k == 1) {
                walls[i].nodeID2 = next;
                walls[i].height = qMax(h1, h2);
                walls[i].slant = h2 - h1;
            }else{
            // Shift the textures to keep them continuous
                Wall w = src;
                w.nodeID1 = prev;
                w.nodeID2 = next;
                w.height = qMax(h1, h2);
                w.slant = h2 - h1;
                float shift = length * (k - 1) / parts;
                w.surfaces[WALL_SURFACE_FRONT].shiftX += shift;
                w.surfaces[WALL_SURFACE_BACK].shiftX += shift;
                walls.append(w);
            }
            prev = next;
        }
    }
    editedMap->computeAllWalls();
}

void Editor::nodeMerge()
{
    int primary = selectedNode;
    QList<Node> & nodes = editedMap->nodes;
    if (primary < 0 || primary >= nodes.count()) return;

    auto remap = [&](uint16_t & id) {
        if (id != primary && id < nodes.count() && nodes[id].selected) id = primary;
    };

    for (Wall & w : editedMap->walls) {remap(w.nodeID1); remap(w.nodeID2);}
    for (Submap & m : editedMap->submaps) remap(m.nodeID);
    for (Door & d : editedMap->doors) remap(d.nodeID);
    for (Lift & e : editedMap->lifts) remap(e.nodeID);
    for (Sprite & b : editedMap->sprites) remap(b.nodeID);
    for (Light & l : editedMap->lights) remap(l.nodeID);
    for (Speaker & a : editedMap->speakers) remap(a.nodeID);

// Remap the waypoints, dropping consecutive repeats
    for (Path & p : editedMap->paths) {
        int dst = 0;
        for (int j = 0; j < p.nodesCount; j++) {
            uint16_t id = p.nodes[j];
            remap(id);
            if (dst && p.nodes[dst - 1] == id) continue;
            p.nodes[dst++] = id;
        }
        p.nodesCount = dst;
    }

// Drop the walls reduced to a point
    for (int i = 0; i < editedMap->walls.count(); i++) {
        const Wall & w = editedMap->walls[i];
        if (w.nodeID1 == w.nodeID2) wallDelete(i--);
    }

    for (int i = nodes.count() - 1; i >= 0; i--) {
        if (i == primary || !nodes[i].selected) continue;
        nodeDelete(i);
        if (i < primary) primary--;
    }

    nodeDeselectAll();
    nodeSelect(primary);
    editedMap->computeAllWalls();
}

void Editor::nodeCollapse()
{
    QList<Node> & nodes = editedMap->nodes;
    QList<Wall> & walls = editedMap->walls;

// Highest index first, so lower ids stay valid
    for (int c = nodes.count() - 1; c >= 0; c--) {
        if (!nodes[c].selected) continue;

        int first = -1;
        for (int i = 0; i < walls.count() && first < 0; i++)
            if (walls[i].nodeID1 == c || walls[i].nodeID2 == c) first = i;
        if (first < 0) {nodeDelete(c); continue;}

    // The far end of the first wall anchors the others
        int anchor = walls[first].nodeID1 == c ? walls[first].nodeID2 : walls[first].nodeID1;
        float shift = QVector2D(nodes[c].pos.x() - nodes[anchor].pos.x(),
                                nodes[c].pos.z() - nodes[anchor].pos.z()).length();
        wallDelete(first);

        for (int i = 0; i < walls.count(); i++) {
            Wall & w = walls[i];
            if (w.nodeID2 == c) w.nodeID2 = anchor;
            if (w.nodeID1 == c) {
            // Keep the texture in place
                w.nodeID1 = anchor;
                w.surfaces[WALL_SURFACE_FRONT].shiftX -= shift;
                w.surfaces[WALL_SURFACE_BACK].shiftX -= shift;
            }
            if (w.nodeID1 == w.nodeID2) wallDelete(i--);
        }

    // Move the node's objects to the anchor
        for (Submap & m : editedMap->submaps) if (m.nodeID == c) m.nodeID = anchor;
        for (Door & d : editedMap->doors) if (d.nodeID == c) d.nodeID = anchor;
        for (Lift & e : editedMap->lifts) if (e.nodeID == c) e.nodeID = anchor;
        for (Sprite & b : editedMap->sprites) if (b.nodeID == c) b.nodeID = anchor;
        for (Light & l : editedMap->lights) if (l.nodeID == c) l.nodeID = anchor;
        for (Speaker & a : editedMap->speakers) if (a.nodeID == c) a.nodeID = anchor;

        nodeDelete(c);
    }

    nodeDeselectAll();
    selectedNode = EDIT_UNSELECTED;
    editedMap->computeAllWalls();
}

QSet<int> Editor::selectedNodeSet() const
{
    QSet<int> moved;
    auto add = [&](const auto & items) {
        for (const auto & item : items)
            if (item.selected) moved.insert(item.nodeID);
    };

    switch (editMode) {
        case EDIT_MODE_NODES:
        case EDIT_MODE_PATHS:
            for (int i = 0; i < editedMap->nodes.count(); i++)
                if (editedMap->nodes[i].selected) moved.insert(i);
            break;
        case EDIT_MODE_WALLS:
            for (const Wall & w : editedMap->walls) {
                if (!w.selected) continue;
                moved.insert(w.nodeID1);
                moved.insert(w.nodeID2);
            }
            break;
        case EDIT_MODE_SUBMAPS: add(editedMap->submaps); break;
        case EDIT_MODE_DOORS: add(editedMap->doors); break;
        case EDIT_MODE_LIFTS: add(editedMap->lifts); break;
        case EDIT_MODE_SPRITES: add(editedMap->sprites); break;
        case EDIT_MODE_LIGHTS: add(editedMap->lights); break;
        case EDIT_MODE_SPEAKERS: add(editedMap->speakers); break;
        default: break;
    }
    return moved;
}

QVector2D Editor::pivotOf(const QSet<int> & ids) const
{
    QVector2D bbMin(INFINITY, INFINITY), bbMax(-INFINITY, -INFINITY);
    for (int id : ids) {
        QVector2D p = to2D(VIEW_TOP, editedMap->nodes[id].pos);
        bbMin = QVector2D(std::min(bbMin.x(), p.x()), std::min(bbMin.y(), p.y()));
        bbMax = QVector2D(std::max(bbMax.x(), p.x()), std::max(bbMax.y(), p.y()));
    }
    return (bbMin + bbMax) * 0.5f;
}

void Editor::nudge(const QVector3D & dp)
{
    for (int id : selectedNodeSet())
        editedMap->nodes[id].pos += dp;
    editedMap->computeAllWalls();
}

/*****************************************************************************/
void Editor::rotate(float degrees)
{
    QSet<int> moved = selectedNodeSet();
    if (moved.isEmpty()) return;
    QVector2D pivot = pivotOf(moved);

    float c = cosf(degrees * D2R);
    float s = sinf(degrees * D2R);
    for (int id : moved) {
        QVector3D & p = editedMap->nodes[id].pos;
        float dx = p.x() - pivot.x();
        float dz = p.z() - pivot.y();
        p.setX(pivot.x() + dx * c + dz * s);
        p.setZ(pivot.y() - dx * s + dz * c);
    }
    editedMap->computeAllWalls();
}

void Editor::flip(bool horizontal)
{
    QSet<int> moved = selectedNodeSet();
    if (moved.isEmpty()) return;
    QVector2D pivot = pivotOf(moved);

    for (int id : moved) {
        QVector3D & p = editedMap->nodes[id].pos;
        if (horizontal) p.setX(2.0f * pivot.x() - p.x());
        else p.setZ(2.0f * pivot.y() - p.z());
    }

// Reverse the walls so their fronts face the same side
    for (Wall & w : editedMap->walls)
        if (moved.contains(w.nodeID1) && moved.contains(w.nodeID2)) {
            std::swap(w.nodeID1, w.nodeID2);
            w.slant = -w.slant;
        }
    editedMap->computeAllWalls();
}

// From the top view center and the lowest node
void Editor::scale(const QVector3D & factor)
{
    QSet<int> moved = selectedNodeSet();
    if (moved.isEmpty() || factor.x() <= 0.0f || factor.y() <= 0.0f || factor.z() <= 0.0f) return;
    QVector2D pivot = pivotOf(moved);
    float base = INFINITY;
    for (int id : moved)
        base = std::min(base, editedMap->nodes[id].pos.y());

    for (int id : moved) {
        QVector3D & p = editedMap->nodes[id].pos;
        p = QVector3D(pivot.x() + (p.x() - pivot.x()) * factor.x(),
                      base + (p.y() - base) * factor.y(),
                      pivot.y() + (p.z() - pivot.y()) * factor.z());
    }

    for (Wall & w : editedMap->walls)
        if (moved.contains(w.nodeID1) && moved.contains(w.nodeID2)) {
            w.height *= factor.y();
            w.slant *= factor.y();
        }
    editedMap->computeAllWalls();
}

/*****************************************************************************/
void Editor::nodeSelect(int nId)
{
    if (nId >= editedMap->nodes.count()) return;
    editedMap->nodes[nId].selected = true;
    selectedNode = nId;
    if (editMode != EDIT_MODE_PATHS)
        editMode = EDIT_MODE_NODES;
}

bool Editor::nodeAdd(QVector3D pos, int & nId)
{
    Node n{};
    n.pos = pos;
    n.flags = NODE_FLAG_USED;
    n.layerID = LAYER_ID_NONE;
    n.selected = true;

    editedMap->nodes.append(n);
    nId = editedMap->nodes.count() - 1;
    return true;
}

void Editor::nodeDelete(int nId)
{
    if (nId < 0 || nId >= editedMap->nodes.count()) return;

// Delete associated walls
    for (int i = 0; i < editedMap->walls.count(); i++) {
        Wall & w = editedMap->walls[i];
        if (w.nodeID1 == nId || w.nodeID2 == nId) {
            wallDelete(i--);
            continue;
        }
        if (w.nodeID1 > nId) w.nodeID1--;
        if (w.nodeID2 > nId) w.nodeID2--;
    }

// Delete associated submaps
    for (int i = 0; i < editedMap->submaps.count(); i++) {
        Submap & m = editedMap->submaps[i];
        if (m.nodeID == nId) {
            submapDelete(i--);
            continue;
        }
        if (m.nodeID > nId) m.nodeID--;
    }

// Delete associated doors
    for (int i = 0; i < editedMap->doors.count(); i++) {
        Door & d = editedMap->doors[i];
        if (d.nodeID == nId) {
            doorDelete(i--);
            continue;
        }
        if (d.nodeID > nId) d.nodeID--;
    }

// Delete associated sprites
    for (int i = 0; i < editedMap->sprites.count(); i++) {
        Sprite & b = editedMap->sprites[i];
        if (b.nodeID == nId) {
            spriteDelete(i--);
            continue;
        }
        if (b.nodeID > nId) b.nodeID--;
    }

// Delete associated lights
    for (int i = 0; i < editedMap->lights.count(); i++) {
        Light & l = editedMap->lights[i];
        if (l.nodeID == nId) {
            lightDelete(i--);
            continue;
        }
        if (l.nodeID > nId) l.nodeID--;
    }

// Delete associated lifts
    for (int i = 0; i < editedMap->lifts.count(); i++) {
        Lift & e = editedMap->lifts[i];
        if (e.nodeID == nId) {
            liftDelete(i--);
            continue;
        }
        if (e.nodeID > nId) e.nodeID--;
    }

// Delete associated speakers
    for (int i = 0; i < editedMap->speakers.count(); i++) {
        Speaker & a = editedMap->speakers[i];
        if (a.nodeID == nId) {
            speakerDelete(i--);
            continue;
        }
        if (a.nodeID > nId) a.nodeID--;
    }

// Fix up the path waypoints
    for (int i = 0; i < editedMap->paths.count(); i++) {
        Path & p = editedMap->paths[i];
        int dst = 0;
        for (int j = 0; j < p.nodesCount; j++) {
            uint16_t id = p.nodes[j];
            if (id == nId) continue;
            p.nodes[dst++] = id > nId ? id - 1 : id;
        }
        p.nodesCount = dst;
    }

    editedMap->nodes.removeAt(nId);
}

void Editor::nodeSelectAll()
{
    for (int i = 0; i < editedMap->nodes.count(); i++)
        editedMap->nodes[i].selected = nodeSelectable(editedMap->nodes[i]);
}

void Editor::nodeDeselectAll()
{
    for (int i = 0; i < editedMap->nodes.count(); i++)
        editedMap->nodes[i].selected = false;
}

bool Editor::nodeFindInCircle(VIEW_MODES mode, QVector2D pos, int & nId)
{
    return findInCircle<Node>(mode, pos, nId,
                            editedMap->nodes,
                            [this](const Node& n) {return static_cast<int>(&n - editedMap->nodes.data());},
                            selectedNode);
}

bool Editor::nodeFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & nId)
{
    return findInRect<Node>(mode, c1, c2, nId,
                            editedMap->nodes,
                            [this](const Node& n) {return static_cast<int>(&n - editedMap->nodes.data());});
}

/*****************************************************************************/
void Editor::wallSelect(int wId)
{
    if (wId >= editedMap->walls.count()) return;
    editedMap->walls[wId].selected = true;
    selectedWall = wId;
    editMode = EDIT_MODE_WALLS;
}

bool Editor::wallAdd(int n1, int n2, uint16_t texId, int & wId)
{
    Wall w{};
    w.nodeID1 = n1;
    w.nodeID2 = n2;
    w.height = 16.0f;
    w.flags = WALL_FLAG_BACKCULLED;

    w.surfaces[WALL_SURFACE_FRONT].id = texId;
    w.surfaces[WALL_SURFACE_FRONT].scaleX = 8.0f;
    w.surfaces[WALL_SURFACE_FRONT].scaleY = 8.0f;

    w.surfaces[WALL_SURFACE_BACK].id = texId;
    w.surfaces[WALL_SURFACE_BACK].scaleX = 8.0f;
    w.surfaces[WALL_SURFACE_BACK].scaleY = 8.0f;

    w.surfaces[WALL_SURFACE_CEILING].id = 1;
    w.surfaces[WALL_SURFACE_CEILING].scaleX = 8.0f;
    w.surfaces[WALL_SURFACE_CEILING].scaleY = 8.0f;

    w.surfaces[WALL_SURFACE_FLOOR].id = 0;
    w.surfaces[WALL_SURFACE_FLOOR].scaleX = 8.0f;
    w.surfaces[WALL_SURFACE_FLOOR].scaleY = 8.0f;

    editedMap->walls.append(w);
    wId = editedMap->walls.count() - 1;
    return true;
}

void Editor::wallDelete(int wId)
{
    if (wId < 0 || wId >= editedMap->walls.count()) return;
    editedMap->walls.removeAt(wId);
}

void Editor::wallSelectAll()
{
    for (int i = 0; i < editedMap->walls.count(); i++)
        editedMap->walls[i].selected = wallSelectable(editedMap->walls[i]);
}

void Editor::wallDeselectAll()
{
    for (int i = 0; i < editedMap->walls.count(); i++)
        editedMap->walls[i].selected = false;
    editor.selectedWall = EDIT_UNSELECTED;
}

bool Editor::wallFindInCircle(VIEW_MODES mode, QVector2D pos, int & wId)
{
    wId = -1;
    int nOff = selectedWall < 0 ? 0 : selectedWall + 1;
    int count = editedMap->walls.count();
// Nearest wins, ties cycle
    float tie = 0.5f / getZoom();
    if (mode == VIEW_TOP) {
        float rMin = EDITOR_PICK_RADIUS / getZoom() + tie;
        for (int i = 0; i < count; i++) {
            int index = (i + nOff) % count;
            Wall & w = editedMap->walls[index];
            if (!wallSelectable(w)) continue;
            if (w.length == 0.0f) continue;

            Node & n1 = editedMap->nodes[w.nodeID1];
            QVector2D np = pos - QVector2D(n1.pos.x(), n1.pos.z());

            float dp = QVector2D::dotProduct(np, w.dir);
            if (dp < 0.0f || dp > w.length) continue;

            float dr = fabsf(QVector2D::dotProduct(np, w.normal));
            if (dr >= rMin - tie) continue;

            rMin = dr;
            wId = index;
        }

    }else{
        float rMin = 65536.0f;
        for (int i = 0; i < count; i++) {
            int index = (i + nOff) % count;
            Wall & w = editedMap->walls[index];
            if (!wallSelectable(w)) continue;
            Node & n1 = editedMap->nodes[w.nodeID1];
            Node & n2 = editedMap->nodes[w.nodeID2];
            QVector2D n1p = to2D(mode, n1.pos);
            QVector2D n2p = to2D(mode, n2.pos);

        // Edge-on walls are picked from another view
            float dx = n2p.x() - n1p.x();
            if (dx == 0.0f) continue;
            float t = (pos.x() - n1p.x()) / dx;
            if (t < 0.0f || t > 1.0f) continue;

        // Wall span at the cursor column (screen Y points down)
            float yBot = n1p.y() + (n2p.y() - n1p.y()) * t;
            float yTop = yBot - (wallHeight1(w) + w.slant * t);
            if (pos.y() > yBot || pos.y() < yTop) continue;

            float r = wallAnchor(mode, w).distanceToPoint(pos);
            if (r >= rMin - tie) continue;

            rMin = r;
            wId = index;
        }
    }

    return wId >= 0;
}

QVector2D Editor::wallAnchor(VIEW_MODES mode, const Wall & w) const
{
// Center of the projected wall
    QVector2D n1p = to2D(mode, editedMap->nodes[w.nodeID1].pos);
    QVector2D n2p = to2D(mode, editedMap->nodes[w.nodeID2].pos);
    QVector2D hp(0.0f, -(wallHeight1(w) + wallHeight2(w)) * 0.5f);
    return (n1p + n2p + hp) * 0.5f;
}

bool Editor::wallFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & wId)
{
    wId = -1;

    for (int i = 0; i < editedMap->walls.count(); i++) {
        Wall & w = editedMap->walls[i];
        if (!wallSelectable(w)) continue;
        Node & n1 = editedMap->nodes[w.nodeID1];
        Node & n2 = editedMap->nodes[w.nodeID2];
        QVector2D np1 = to2D(mode, n1.pos);
        QVector2D np2 = to2D(mode, n2.pos);

        if (mode == VIEW_TOP) {
        // Both nodes inside the rectangle
            QVector2D n1d1 = c1 - np1;
            QVector2D n1d2 = c2 - np1;
            if (n1d1.x() * n1d2.x() > 0.0f) continue;
            if (n1d1.y() * n1d2.y() > 0.0f) continue;

            QVector2D n2d1 = c1 - np2;
            QVector2D n2d2 = c2 - np2;
            if (n2d1.x() * n2d2.x() > 0.0f) continue;
            if (n2d1.y() * n2d2.y() > 0.0f) continue;

        }else{
        // Wall anchor inside the rectangle
            QVector2D ap = wallAnchor(mode, w);
            QVector2D ad1 = c1 - ap;
            QVector2D ad2 = c2 - ap;
            if (ad1.x() * ad2.x() > 0.0f) continue;
            if (ad1.y() * ad2.y() > 0.0f) continue;
        }

        w.selected = true;
        wId = i;
    }

    return wId >= 0;
}

/*****************************************************************************/
void Editor::submapSelect(int mId)
{
    if (mId >= editedMap->submaps.count()) return;
    editedMap->submaps[mId].selected = true;
    selectedSubmap = mId;
    editMode = EDIT_MODE_SUBMAPS;
}

bool Editor::submapAdd(int node, int & mId)
{
    Submap m{};
    m.nodeID = node;
    m.pan = 0.0f;
    m.scale = 1.0f;

    editedMap->submaps.append(m);
    mId = editedMap->submaps.count() - 1;
    return true;
}

void Editor::submapDelete(int mId)
{
    if (mId < 0 || mId >= editedMap->submaps.count()) return;
    editedMap->submaps.removeAt(mId);

// maps only mirrors submaps after a loadSubmaps()
    if (mId < editedMap->maps.count())
        editedMap->maps.remove(mId);
}

void Editor::submapSelectAll()
{
    selectAllItems(editedMap->submaps);
}

void Editor::submapDeselectAll()
{
    for (int i = 0; i < editedMap->submaps.count(); i++)
        editedMap->submaps[i].selected = false;
    editor.selectedSubmap = EDIT_UNSELECTED;
}

bool Editor::submapFindInCircle(VIEW_MODES mode, QVector2D pos, int & mId)
{
    return findInCircle<Submap>(mode, pos, mId,
        editedMap->submaps,
        [](const Submap& m) { return m.nodeID; },
        selectedSubmap);
}

bool Editor::submapFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & mId)
{
    return findInRect<Submap>(mode, c1, c2, mId,
        editedMap->submaps,
        [](const Submap& m) { return m.nodeID; });
}

/*****************************************************************************/
void Editor::doorSelect(int dId)
{
    if (dId >= editedMap->doors.count()) return;
    editedMap->doors[dId].selected = true;
    selectedDoor = dId;
    editMode = EDIT_MODE_DOORS;
}

bool Editor::doorAdd(int node, uint16_t texId, int & dId)
{
    Door d{};
    d.nodeID = node;
    d.width = 8.0f;
    d.height = 16.0f;
    d.thick = 0.25f;
    d.angle = 0.0f;
    d.swing = 90.0f;
    d.time = 2.0f;
    d.mode = DOOR_MODE_PIVOT;
    d.easing = EASING_IN_OUT_QUAD;

    d.surfaces[DOOR_SURFACE_FRONT].id = texId;
    d.surfaces[DOOR_SURFACE_FRONT].scaleX = 8.0f;
    d.surfaces[DOOR_SURFACE_FRONT].scaleY = 8.0f;

    d.surfaces[DOOR_SURFACE_BACK].id = texId;
    d.surfaces[DOOR_SURFACE_BACK].scaleX = 8.0f;
    d.surfaces[DOOR_SURFACE_BACK].scaleY = 8.0f;

    d.surfaces[DOOR_SURFACE_SIDE].id = 0;
    d.surfaces[DOOR_SURFACE_SIDE].scaleX = 8.0f;
    d.surfaces[DOOR_SURFACE_SIDE].scaleY = 8.0f;

    editedMap->doors.append(d);
    dId = editedMap->doors.count() - 1;
    return true;
}

void Editor::doorDelete(int dId)
{
    if (dId < 0 || dId >= editedMap->doors.count()) return;
    editedMap->doors.removeAt(dId);
}

void Editor::doorSelectAll()
{
    selectAllItems(editedMap->doors);
}

void Editor::doorDeselectAll()
{
    for (int i = 0; i < editedMap->doors.count(); i++)
        editedMap->doors[i].selected = false;
    editor.selectedDoor = EDIT_UNSELECTED;
}

bool Editor::doorFindInCircle(VIEW_MODES mode, QVector2D pos, int & dId)
{
    return findInCircle<Door>(mode, pos, dId,
        editedMap->doors,
        [](const Door& d) { return d.nodeID; },
        selectedDoor);
}

bool Editor::doorFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & dId)
{
    return findInRect<Door>(mode, c1, c2, dId,
        editedMap->doors,
        [](const Door& d) { return d.nodeID; });
}

/*****************************************************************************/
void Editor::liftSelect(int eId)
{
    if (eId >= editedMap->lifts.count()) return;
    editedMap->lifts[eId].selected = true;
    selectedLift = eId;
    editMode = EDIT_MODE_LIFTS;
}

bool Editor::liftAdd(int node, uint16_t texId, int & eId)
{
    Lift e{};
    e.nodeID = node;
    e.width = 8.0f;
    e.length = 8.0f;
    e.thick = 1.0f;
    e.travel = 16.0f;
    e.time = 2.0f;
    e.mode = LIFT_MODE_Y_AXIS;
    e.easing = EASING_IN_OUT_QUAD;

    e.surfaces[LIFT_SURFACE_TOP].id = texId;
    e.surfaces[LIFT_SURFACE_TOP].scaleX = 8.0f;
    e.surfaces[LIFT_SURFACE_TOP].scaleY = 8.0f;

    e.surfaces[LIFT_SURFACE_BOTTOM].id = texId;
    e.surfaces[LIFT_SURFACE_BOTTOM].scaleX = 8.0f;
    e.surfaces[LIFT_SURFACE_BOTTOM].scaleY = 8.0f;

    e.surfaces[LIFT_SURFACE_SIDES].id = 0;
    e.surfaces[LIFT_SURFACE_SIDES].scaleX = 8.0f;
    e.surfaces[LIFT_SURFACE_SIDES].scaleY = 8.0f;

    editedMap->lifts.append(e);
    eId = editedMap->lifts.count() - 1;
    return true;
}

void Editor::liftDelete(int eId)
{
    if (eId < 0 || eId >= editedMap->lifts.count()) return;
    editedMap->lifts.removeAt(eId);
}

void Editor::liftSelectAll()
{
    selectAllItems(editedMap->lifts);
}

void Editor::liftDeselectAll()
{
    for (int i = 0; i < editedMap->lifts.count(); i++)
        editedMap->lifts[i].selected = false;
    editor.selectedLift = EDIT_UNSELECTED;
}

bool Editor::liftFindInCircle(VIEW_MODES mode, QVector2D pos, int & eId)
{
    return findInCircle<Lift>(mode, pos, eId,
        editedMap->lifts,
        [](const Lift& e) { return e.nodeID; },
        selectedLift);
}

bool Editor::liftFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & eId)
{
    return findInRect<Lift>(mode, c1, c2, eId,
        editedMap->lifts,
        [](const Lift& e) { return e.nodeID; });
}

/*****************************************************************************/
void Editor::spriteSelect(int bId)
{
    if (bId >= editedMap->sprites.count()) return;
    editedMap->sprites[bId].selected = true;
    selectedSprite = bId;
    editMode = EDIT_MODE_SPRITES;
}

bool Editor::spriteAdd(int node, uint16_t texId, int & bId)
{
    Sprite b{};
    b.nodeID = node;

    b.width = 16.0f;
    b.height = 16.0f;
    b.pan = 0.0f;
    b.surface.id = texId;
    b.surface.scaleX = 8.0f;
    b.surface.scaleY = 8.0f;
    b.flags = SPRITE_FLAG_AUTOPAN;

    editedMap->sprites.append(b);
    bId = editedMap->sprites.count() - 1;
    return true;
}

void Editor::spriteDelete(int bId)
{
    if (bId < 0 || bId >= editedMap->sprites.count()) return;
    editedMap->sprites.removeAt(bId);
}

void Editor::spriteSelectAll()
{
    selectAllItems(editedMap->sprites);
}

void Editor::spriteDeselectAll()
{
    for (int i = 0; i < editedMap->sprites.count(); i++)
        editedMap->sprites[i].selected = false;
    editor.selectedSprite = EDIT_UNSELECTED;
}

bool Editor::spriteFindInCircle(VIEW_MODES mode, QVector2D pos, int & bId)
{
    return findInCircle<Sprite>(mode, pos, bId,
        editedMap->sprites,
        [](const Sprite& s) { return s.nodeID; },
        selectedSprite);
}

bool Editor::spriteFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & bId)
{
    return findInRect<Sprite>(mode, c1, c2, bId,
        editedMap->sprites,
        [](const Sprite& s) { return s.nodeID; });
}

/*****************************************************************************/
void Editor::lightSelect(int lId)
{
    if (lId >= editedMap->lights.count()) return;
    editedMap->lights[lId].selected = true;
    selectedLight = lId;
    editMode = EDIT_MODE_LIGHTS;
}

bool Editor::lightAdd(int node, int & lId)
{
    Light l{};
    l.nodeID = node;
    l.colorA = 0xFFFFFF;
    l.colorB = 0x404040;
    l.strength = 4.0f;
    l.falloff = 64.0f;
    l.speed = 1.0f;
    l.anim = LIGHT_ANIM_COLOR_A;
    l.flags = LIGHT_FLAG_ENABLE;

    editedMap->lights.append(l);
    lId = editedMap->lights.count() - 1;
    return true;
}

void Editor::lightDelete(int lId)
{
    if (lId < 0 || lId >= editedMap->lights.count()) return;
    editedMap->lights.removeAt(lId);
}

void Editor::lightSelectAll()
{
    selectAllItems(editedMap->lights);
}

void Editor::lightDeselectAll()
{
    for (int i = 0; i < editedMap->lights.count(); i++)
        editedMap->lights[i].selected = false;
    editor.selectedLight = EDIT_UNSELECTED;
}

bool Editor::lightFindInCircle(VIEW_MODES mode, QVector2D pos, int & lId)
{
    return findInCircle<Light>(mode, pos, lId,
        editedMap->lights,
        [](const Light& s) { return s.nodeID; },
        selectedLight);
}

bool Editor::lightFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & lId)
{
    return findInRect<Light>(mode, c1, c2, lId,
        editedMap->lights,
        [](const Light& s) { return s.nodeID; });
}

/*****************************************************************************/
void Editor::speakerSelect(int aId)
{
    if (aId >= editedMap->speakers.count()) return;
    editedMap->speakers[aId].selected = true;
    selectedSpeaker = aId;
    editMode = EDIT_MODE_SPEAKERS;
}

bool Editor::speakerAdd(int node, int & aId)
{
    Speaker a{};
    a.nodeID = node;

    a.volume = 1.0f;
    a.size = 2.0f;
    a.pan = 0.0f;
    a.flags = SPEAKER_FLAG_OMNI | SPEAKER_FLAG_TRIGGER;

    editedMap->speakers.append(a);
    aId = editedMap->speakers.count() - 1;
    return true;
}

void Editor::speakerDelete(int aId)
{
    if (aId < 0 || aId >= editedMap->speakers.count()) return;
    editedMap->speakers.removeAt(aId);

// Keep the sounds list aligned with the speakers
    if (aId < editedMap->sounds.count()) {
        audio.soundUnload(editedMap->sounds[aId]);
        editedMap->sounds.removeAt(aId);
    }
}

void Editor::speakerSelectAll()
{
    selectAllItems(editedMap->speakers);
}

void Editor::speakerDeselectAll()
{
    for (int i = 0; i < editedMap->speakers.count(); i++)
        editedMap->speakers[i].selected = false;
    editor.selectedSpeaker = EDIT_UNSELECTED;
}

bool Editor::speakerFindInCircle(VIEW_MODES mode, QVector2D pos, int & aId)
{
    return findInCircle<Speaker>(mode, pos, aId,
        editedMap->speakers,
        [](const Speaker& s) { return s.nodeID; },
        selectedSpeaker);
}

bool Editor::speakerFindInRect(VIEW_MODES mode, QVector2D c1, QVector2D c2, int & aId)
{
    return findInRect<Speaker>(mode, c1, c2, aId,
        editedMap->speakers,
        [](const Speaker& s) { return s.nodeID; });
}

/*****************************************************************************/
void Editor::pathSelect(int pId)
{
    if (pId >= editedMap->paths.count()) return;
    editedMap->paths[pId].selected = true;
    selectedPath = pId;
    editMode = EDIT_MODE_PATHS;
}

bool Editor::pathAdd(int & pId)
{
    Path p{};
    strcpy(p.name, "NewPath");

    editedMap->paths.append(p);
    pId = editedMap->paths.count() - 1;
    return true;
}

void Editor::pathDelete(int pId)
{
    if (pId < 0 || pId >= editedMap->paths.count()) return;
    editedMap->paths.removeAt(pId);
}

void Editor::pathSelectAll()
{
    for (int i = 0; i < editedMap->paths.count(); i++)
        editedMap->paths[i].selected = true;
}

void Editor::pathDeselectAll()
{
    for (int i = 0; i < editedMap->paths.count(); i++)
        editedMap->paths[i].selected = false;
    editor.selectedPath = EDIT_UNSELECTED;
}

/*****************************************************************************/
bool Editor::layerAdd(int & zId)
{
    QList<Layer> & layers = editedMap->layers;
    if (layers.count() >= LAYER_ID_NONE)
        return false;

    Layer z{};
    z.flags = LAYER_FLAG_VISIBLE;

// Find a default layer name
    int number = layers.count();
    bool used = true;
    while (used) {
        snprintf(z.name, sizeof(z.name), "Layer %d", ++number);
        used = false;
        for (const Layer & other : layers)
            if (strcmp(other.name, z.name) == 0) used = true;
    }

    layers.append(z);
    zId = layers.count() - 1;
    return true;
}

void Editor::layerDelete(int zId)
{
    if (zId < 0 || zId >= editedMap->layers.count()) return;

// The next layers move down by one
    auto remap = [zId](uint16_t & id) {
        if (id == LAYER_ID_NONE || id < zId) return;
        if (id == zId) id = LAYER_ID_NONE; else id--;
    };
    for (Node & n : editedMap->nodes) remap(n.layerID);
    for (Node & n : copyNodes) remap(n.layerID);
    remap(selectedLayerID);

    editedMap->layers.removeAt(zId);
}

void Editor::layerAttach(uint16_t layerID)
{
    if (layerID != LAYER_ID_NONE && layerID >= editedMap->layers.count()) return;
    if (layerLocked(layerID)) return;
    for (int id : selectedNodeSet())
        editedMap->nodes[id].layerID = layerID;
}

void Editor::layerSelect(uint16_t layerID, bool select)
{
    if (layerID >= editedMap->layers.count()) return;
    QList<Node> & nodes = editedMap->nodes;
    QList<Wall> & walls = editedMap->walls;

    auto mark = [select](bool & item, int index, int & selected) {
        item = select;
        if (select) selected = index;
        else if (selected == index) selected = EDIT_UNSELECTED;
    };
    auto markItems = [&](auto & items, int & selected) {
        for (int i = 0; i < items.count(); i++) {
            const Node & n = nodes[items[i].nodeID];
            if (n.layerID == layerID && nodeSelectable(n)) mark(items[i].selected, i, selected);
        }
    };

    switch (editMode) {
        case EDIT_MODE_NODES:
        case EDIT_MODE_PATHS:
            for (int i = 0; i < nodes.count(); i++)
                if (nodes[i].layerID == layerID && nodeSelectable(nodes[i])) mark(nodes[i].selected, i, selectedNode);
            break;
        case EDIT_MODE_WALLS:
        // Both nodes in the layer
            for (int i = 0; i < walls.count(); i++) {
                Wall & w = walls[i];
                if (nodes[w.nodeID1].layerID != layerID || nodes[w.nodeID2].layerID != layerID) continue;
                if (wallSelectable(w)) mark(w.selected, i, selectedWall);
            }
            break;
        case EDIT_MODE_SUBMAPS: markItems(editedMap->submaps, selectedSubmap); break;
        case EDIT_MODE_DOORS: markItems(editedMap->doors, selectedDoor); break;
        case EDIT_MODE_LIFTS: markItems(editedMap->lifts, selectedLift); break;
        case EDIT_MODE_SPRITES: markItems(editedMap->sprites, selectedSprite); break;
        case EDIT_MODE_LIGHTS: markItems(editedMap->lights, selectedLight); break;
        case EDIT_MODE_SPEAKERS: markItems(editedMap->speakers, selectedSpeaker); break;
        default: break;
    }
}

void Editor::layerReset()
{
    selectedLayerID = LAYER_ID_NONE;
    for (Node & n : copyNodes) n.layerID = LAYER_ID_NONE;
}

/*****************************************************************************/
float Editor::effectiveGridSize() const
{
    if (!gridSnap || !gridSize) return 0.25f;
    return gridSize;
}

/*****************************************************************************/
void Editor::snapCoords(QVector2D & pos)
{
    float gs = effectiveGridSize();
    float r = 0.5f * gs;
    float rx = copysignf(r, pos.x());
    float rz = copysignf(r, pos.y());
    pos.setX((int)((pos.x() + rx) / gs) * gs);
    pos.setY((int)((pos.y() + rz) / gs) * gs);
}

bool Editor::nodeVisible(const Node & n) const
{
    if (n.pos.y() < scissorMinY || n.pos.y() > scissorMaxY) return false;
    if (n.layerID >= editedMap->layers.count()) return true;
    return editedMap->layers[n.layerID].flags & LAYER_FLAG_VISIBLE;
}

bool Editor::wallVisible(const Wall & w) const
{
    return nodeVisible(editedMap->nodes[w.nodeID1]) || nodeVisible(editedMap->nodes[w.nodeID2]);
}

bool Editor::layerLocked(uint16_t layerID) const
{
    if (layerID >= editedMap->layers.count()) return false;
    return editedMap->layers[layerID].flags & LAYER_FLAG_LOCKED;
}

bool Editor::nodeLocked(const Node & n) const {return layerLocked(n.layerID);}

bool Editor::wallLocked(const Wall & w) const
{
    return nodeLocked(editedMap->nodes[w.nodeID1]) || nodeLocked(editedMap->nodes[w.nodeID2]);
}

bool Editor::nodeSelectable(const Node & n) const {return nodeVisible(n) && !nodeLocked(n);}
bool Editor::wallSelectable(const Wall & w) const {return wallVisible(w) && !wallLocked(w);}

void Editor::updateHidden()
{
    bool changed = false;
    for (Node & n : editedMap->nodes) {
        bool hidden = !nodeVisible(n);
        if (n.hidden != hidden) changed = true;
        n.hidden = hidden;
    }
// Hidden lights and walls change the glowmap
    if (changed) renderer.flags |= Renderer::FLAG_GLOWMAP_REBUILD;
}

void Editor::filterSelection()
{
    for (int i = 0; i < editedMap->nodes.count(); i++) {
        if (nodeSelectable(editedMap->nodes[i])) continue;
        editedMap->nodes[i].selected = false;
        if (selectedNode == i) selectedNode = EDIT_UNSELECTED;
    }
    for (int i = 0; i < editedMap->walls.count(); i++) {
        if (wallSelectable(editedMap->walls[i])) continue;
        editedMap->walls[i].selected = false;
        if (selectedWall == i) selectedWall = EDIT_UNSELECTED;
    }
    filterItems(editedMap->submaps, selectedSubmap);
    filterItems(editedMap->doors, selectedDoor);
    filterItems(editedMap->lifts, selectedLift);
    filterItems(editedMap->sprites, selectedSprite);
    filterItems(editedMap->lights, selectedLight);
    filterItems(editedMap->speakers, selectedSpeaker);
}

float Editor::getZoom() const
{
    return exp2f(zoomLevel* 0.5f);
}

/*****************************************************************************/
QVector2D Editor::to2D(VIEW_MODES mode, const QVector3D & pos)
{
    if (mode == VIEW_TOP) return QVector2D(pos.x(), pos.z());
    if (mode == VIEW_SIDE) return QVector2D(-pos.z(), -pos.y());
    if (mode == VIEW_FRONT) return QVector2D(pos.x(), -pos.y());
    return QVector2D(0.0f, 0.0f);
}

QVector3D Editor::to3D(VIEW_MODES mode, const QVector2D & pos, const QVector3D & ref)
{
    if (mode == VIEW_TOP) return QVector3D(pos.x(), ref.y(), pos.y());
    if (mode == VIEW_SIDE) return QVector3D(ref.x(), -pos.y(), -pos.x());
    if (mode == VIEW_FRONT) return QVector3D(pos.x(), -pos.y(), ref.z());
    return ref;
}

/*****************************************************************************/
template <typename T, typename Container>
bool Editor::findInCircle(
    VIEW_MODES mode,
    const QVector2D& pos,
    int& outId,
    const Container& items,
    std::function<int(const T&)> getNodeId,
    int selectedIndex)
{
    outId = -1;
    float tie = 0.5f / getZoom();
    float rMin = EDITOR_PICK_RADIUS / getZoom() + tie;

    int count = items.count();
    int offset = selectedIndex < 0 ? 0 : selectedIndex + 1;

// Nearest wins, ties cycle
    for (int i = 0; i < count; i++) {
        int index = (i + offset) % count;
        const T & item = items[index];
        const Node & n = editedMap->nodes[getNodeId(item)];
        if (!nodeSelectable(n)) continue;
        QVector2D np = to2D(mode, n.pos);
        float r = np.distanceToPoint(pos);
        if (r >= rMin - tie) continue;
        rMin = r;
        outId = index;
    }

    return outId != -1;
}

template <typename T, typename Container>
bool Editor::findInRect(
    VIEW_MODES mode,
    const QVector2D & c1,
    const QVector2D & c2,
    int& outId,
    const Container & items,
    std::function<int(const T &)> getNodeId)
{
    outId = -1;

    for (int i = 0; i < items.count(); i++) {
        const T & item = items[i];
        Node & n = editedMap->nodes[getNodeId(item)];
        if (!nodeSelectable(n)) continue;
        QVector2D np = to2D(mode, n.pos);
        QVector2D d1 = c1 - np;
        QVector2D d2 = c2 - np;
        if (d1.x() * d2.x() > 0.0f) continue;
        if (d1.y() * d2.y() > 0.0f) continue;
        n.selected = true;
        outId = i;
    }

    return outId != -1;
}
