/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    editor main window
*/

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "renderwindow.h"

#include "editor.h"
#include "map.h"

#include <QMainWindow>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QList>
#include <QShortcut>
#include <QTimer>
#include <QElapsedTimer>

#include <functional>

class DlgStaircase;
class QTreeWidgetItem;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    EDIT_MODES uiEditMode;
    bool viewEnableTop;
    bool viewEnableSide;
    bool viewEnableFront;
    bool viewEnable3D;

    bool once;
    QTimer * renderTimer;
    QTimer * uiTimer;
    RenderWindow * renderWindow;
    bool wallPickPending;
    bool wallPickAdd;

// Render metrics, reported once per second
    QElapsedTimer metricsClock;
    qint64 metricsSum = 0;
    qint64 metricsMin = 0;
    qint64 metricsMax = 0;
    int metricsFrames = 0;
    void updateRenderMetrics(qint64 ns);

    void setEditMode(EDIT_MODES mode);
    void setTexture(uint16_t texId);

    void updateNodeProperties();
    void updateWallProperties();
    void updateWallSlant();
    void updateWallTexture();
    void updateSubmapProperties();
    void updateDoorProperties();
    void updateDoorTexture();
    void updateLiftProperties();
    void updateLiftTexture();
    void updateSpriteProperties();
    void updateSpriteTexture();
    void updateLightProperties();
    void updateSpeakerProperties();
    void updatePathProperties();
    void updateTagProperties();
    void updateLayerProperties();
    void updateSunProperties();
    void updateFogProperties();
    void updateGlowmapProperties();
    void updateEngineProperties();
    void updateEditorProperties();

    /// \brief Refresh every per-object properties panel
    void updateObjectProperties();
    /// \brief Refresh the object panels and the layers list
    void updateAllProperties();
    /// \brief Deselect what became hidden or locked, refresh the object panels
    void updateSelection();

    void refreshTagCombos();

    /// \brief Refill the layers of the node panel, None comes last
    void refreshLayerCombo();
    void updateLayerActions();

    void pushUndoState();
    void scheduleUndoPush();
    void undo();
    void redo();

    void updateViewpointProperties();
    void updateViewMarkButton();
    void updateViewNormals(bool normals);
    void updateViewMode();

    QString askMapFile(const QString & caption, const QString & startFile);
    bool saveMap(const QString & file, bool submap);
    void setMapFile(const QString & file);
    void mapChanged(const QString & file);

private:
    void resizeUI();
    void resolveWallPick();
    void transformSelection(std::function<void()> apply);
    void resizeEvent(QResizeEvent *event);
    void closeEvent(QCloseEvent *event);

    void createShortcuts();
    void createContextMenu();
    void createLayersList();

    void createRenderWindow();
    void createNetworkWindow();

    DlgStaircase * dlgStaircase;
    void generateStaircase();

    QShortcut * shortcutEditNodes;
    QShortcut * shortcutEditWalls;
    QShortcut * shortcutEditSubmaps;
    QShortcut * shortcutEditDoors;
    QShortcut * shortcutEditLifts;
    QShortcut * shortcutEditSprites;
    QShortcut * shortcutEditLights;
    QShortcut * shortcutEditSpeakers;
    QShortcut * shortcutEditDelete;
    QShortcut * shortcutViewerStore;
    QShortcut * shortcutViewerRecall;

// Viewpoint bookmark, one slot per map file, kept in the editor settings
    QString mapFile;
    QString viewMarkKey() const;

// Last submap file written by Save submap as, reset by New map and Load map
    QString submapFile;

private slots:
    void timerRender_tick();
    void timerUI_tick();
    void contextMenu_show(const QPoint &pos);

    void on_setNodeMode();
    void on_setWallMode();
    void on_setSubmapMode();
    void on_setDoorMode();
    void on_setLiftMode();
    void on_setSpriteMode();
    void on_setLightMode();
    void on_setSpeakerMode();
    void on_deleteCurrent();

    void on_tabEditorModes_currentChanged(int index);

    void on_checkEditorSnap_toggled(bool checked);
    void on_comboEditorSnap_currentIndexChanged(int index);
    void on_scrollTextures_valueChanged(int value);

    void on_spinNodeX_valueChanged(double arg1);
    void on_spinNodeY_valueChanged(double arg1);
    void on_spinNodeZ_valueChanged(double arg1);
    void on_spinNodeMetaA_valueChanged(double arg1);
    void on_spinNodeMetaB_valueChanged(double arg1);
    void on_spinNodeMetaC_valueChanged(double arg1);
    void on_comboNodeTag_currentIndexChanged(int index);
    void on_comboNodeLayer_activated(int index);
    void on_listNodes_itemSelectionChanged();
    void on_pushNodeAddSubmap_clicked();
    void on_pushNodeAddDoor_clicked();
    void on_pushNodeAddLight_clicked();
    void on_pushNodeAddSprite_clicked();
    void on_pushNodeAddSpeaker_clicked();
    void on_pushNodeDelete_clicked();

    void on_spinWallHeight_valueChanged(double arg1);
    void on_spinWallSlant_valueChanged(double arg1);
    void on_spinWallFloorFrontDrop_valueChanged(double arg1);
    void on_spinWallFloorBackDrop_valueChanged(double arg1);
    void on_spinWallCeilingFrontDrop_valueChanged(double arg1);
    void on_spinWallCeilingBackDrop_valueChanged(double arg1);
    void on_comboWallTexture_currentIndexChanged(int index);
    void on_wdgWallSurface_surfaceChanged(const Surface & surface);
    void on_checkWallInvisible_toggled(bool checked);
    void on_checkWallBackculled_toggled(bool checked);
    void on_checkWallCeilingFront_toggled(bool checked);
    void on_checkWallCeilingBack_toggled(bool checked);
    void on_checkWallFloorFront_toggled(bool checked);
    void on_checkWallFloorBack_toggled(bool checked);
    void on_pushWallSwap_clicked();
    void on_pushWallDelete_clicked();

    void on_plainSubmapName_textChanged();
    void on_comboSubmapTag_currentIndexChanged(int index);
    void on_spinSubmapPan_valueChanged(double arg1);
    void on_spinSubmapScale_valueChanged(double arg1);
    void on_pushSubmapBrowse_clicked();
    void on_pushSubmapDelete_clicked();

    void on_plainDoorName_textChanged();
    void on_comboDoorTag_currentIndexChanged(int index);
    void on_spinDoorWidth_valueChanged(double arg1);
    void on_spinDoorHeight_valueChanged(double arg1);
    void on_spinDoorThick_valueChanged(double arg1);
    void on_comboDoorMode_currentIndexChanged(int index);
    void on_spinDoorAngle_valueChanged(double arg1);
    void on_spinDoorSwing_valueChanged(double arg1);
    void on_spinDoorTime_valueChanged(double arg1);
    void on_checkDoorLocked_toggled(bool checked);
    void on_comboDoorEasing_currentIndexChanged(int index);
    void on_comboDoorTexture_currentIndexChanged(int index);
    void on_wdgDoorSurface_surfaceChanged(const Surface & surface);
    void on_pushDoorOpen_clicked();
    void on_pushDoorClose_clicked();
    void on_pushDoorShake_clicked();
    void on_pushDoorDelete_clicked();

    void on_plainLiftName_textChanged();
    void on_comboLiftTag_currentIndexChanged(int index);
    void on_spinLiftWidth_valueChanged(double arg1);
    void on_spinLiftLength_valueChanged(double arg1);
    void on_spinLiftThick_valueChanged(double arg1);
    void on_spinLiftTravel_valueChanged(double arg1);
    void on_spinLiftTime_valueChanged(double arg1);
    void on_comboLiftMode_currentIndexChanged(int index);
    void on_checkLiftLocked_toggled(bool checked);
    void on_checkLiftHaltable_toggled(bool checked);
    void on_checkLiftContinuous_toggled(bool checked);
    void on_checkLiftReturn_toggled(bool checked);
    void on_comboLiftEasing_currentIndexChanged(int index);
    void on_comboLiftTexture_currentIndexChanged(int index);
    void on_wdgLiftSurface_surfaceChanged(const Surface & surface);
    void on_pushLiftStart_clicked();
    void on_pushLiftStop_clicked();
    void on_pushLiftDelete_clicked();
    void on_pushNodeAddLift_clicked();

    void on_plainSpriteName_textChanged();
    void on_comboSpriteTag_currentIndexChanged(int index);
    void on_spinSpriteWidth_valueChanged(double arg1);
    void on_spinSpriteHeight_valueChanged(double arg1);
    void on_spinSpritePan_valueChanged(double arg1);
    void on_checkSpriteInvisible_toggled(bool checked);
    void on_checkSpriteBackculled_toggled(bool checked);
    void on_checkSpriteShadows_toggled(bool checked);
    void on_checkSpriteAutopan_toggled(bool checked);
    void on_spinSpriteTexture_valueChanged(int arg1);
    void on_pushSpriteDelete_clicked();


    void on_pushLightColorA_clicked();
    void on_pushLightColorB_clicked();
    void on_spinLightStrength_valueChanged(double arg1);
    void on_spinLightFalloff_valueChanged(double value);
    void on_comboLightAnimation_currentIndexChanged(int index);
    void on_spinLightSpeed_valueChanged(double arg1);
    void on_checkLightEnable_toggled(bool checked);
    void on_comboLightTag_currentIndexChanged(int index);
    void on_pushLightDelete_clicked();

    void on_pushTagNew_clicked();
    void on_pushTagDelete_clicked();
    void on_comboTagsList_currentIndexChanged(int index);
    void on_plainTagName_textChanged();
    void on_plainTagValue_textChanged();
    void on_pushTagsLoad_clicked();
    void on_pushTagsSave_clicked();
    void on_pushTagsClear_clicked();

    void on_treeLayers_itemSelectionChanged();
    void on_treeLayers_itemClicked(QTreeWidgetItem * item, int column);
    void on_treeLayers_itemDoubleClicked(QTreeWidgetItem * item, int column);
    void on_treeLayers_itemChanged(QTreeWidgetItem * item, int column);
    void on_pushLayerNew_clicked();
    void on_pushLayerDelete_clicked();

    void on_plainSpeakerName_textChanged();
    void on_comboSpeakerTag_currentIndexChanged(int index);
    void on_spinSpeakerVolume_valueChanged(double arg1);
    void on_spinSpeakerSize_valueChanged(double arg1);
    void on_spinSpeakerPan_valueChanged(double arg1);
    void on_checkSpeakerAuto_toggled(bool checked);
    void on_checkSpeakerTrigger_toggled(bool checked);
    void on_checkSpeakerToggle_toggled(bool checked);
    void on_checkSpeakerLoop_toggled(bool checked);
    void on_checkSpeakerOmni_toggled(bool checked);
    void on_pushSpeakerBrowse_clicked();
    void on_pushSpeakerDelete_clicked();

    void on_comboPathsList_currentIndexChanged(int index);
    void on_plainPathName_textChanged();
    void on_comboPathTag_currentIndexChanged(int index);
    void on_pushPathNew_clicked();
    void on_pushPathDelete_clicked();
    void on_pushPathNodeUp_clicked();
    void on_pushPathNodeDown_clicked();
    void on_pushPathNodesAdd_clicked();
    void on_pushPathNodesClear_clicked();
    void on_listPathNodes_itemSelectionChanged();

    void on_spinViewerX_valueChanged(double arg1);
    void on_spinViewerY_valueChanged(double arg1);
    void on_spinViewerZ_valueChanged(double arg1);
    void on_spinViewerPan_valueChanged(double arg1);
    void on_pushViewerStore_clicked();
    void on_pushViewerRecall_clicked();

    void on_pushViewerTop_toggled(bool checked);
    void on_pushViewerFront_toggled(bool checked);
    void on_pushViewerSide_toggled(bool checked);
    void on_pushViewer3D_toggled(bool checked);

    void on_spinScissorMinY_valueChanged(double arg1);
    void on_spinScissorMaxY_valueChanged(double arg1);

    void on_pushSunAmbient_clicked();
    void on_pushSunRay_clicked();
    void on_spinSunHour_valueChanged(double arg1);
    void on_spinSunAngle_valueChanged(double arg1);
    void on_spinSunAmbient_valueChanged(double arg1);
    void on_spinSunRay_valueChanged(double arg1);

    void on_pushFogColor_clicked();
    void on_spinFogNear_valueChanged(double arg1);
    void on_spinFogFar_valueChanged(double arg1);
    void on_checkFogEnable_toggled(bool checked);

    void on_spinFOVAngle_valueChanged(double arg1);
    void on_spinFOVNear_valueChanged(double arg1);
    void on_spinFOVFar_valueChanged(double arg1);

    void on_checkEditorGravity_toggled(bool checked);
    void on_checkEditorCollisions_toggled(bool checked);
    void on_checkEditorWallSelector_toggled(bool checked);

    void on_checkRendererMultithreadingEnable_toggled(bool checked);
    void on_checkRendererWallsEnable_toggled(bool checked);
    void on_checkRendererSurfacesEnable_toggled(bool checked);
    void on_checkRendererOcclusionEnable_toggled(bool checked);
    void on_checkRendererLightsEnable_toggled(bool checked);
    void on_checkRendererMotionblur_toggled(bool checked);
    void on_checkRendererVignetting_toggled(bool checked);
    void on_checkRendererMipmapping_toggled(bool checked);
    void on_checkRendererSunBleed_toggled(bool checked);
    void on_checkRendererGamma_toggled(bool checked);
    void on_spinRendererOcclusionLength_valueChanged(double arg1);
    void on_spinRendererOcclusionDarken_valueChanged(double arg1);
    void on_spinRendererMotionblurPercent_valueChanged(double arg1);
    void on_spinRendererVignettingInner_valueChanged(double arg1);
    void on_spinRendererVignettingOuter_valueChanged(double arg1);
    void on_spinRendererGammaKRed_valueChanged(double arg1);
    void on_spinRendererGammaKGreen_valueChanged(double arg1);
    void on_spinRendererGammaKBlue_valueChanged(double arg1);

    void on_actionNew_triggered();
    void on_actionLoad_map_triggered();
    void on_actionSave_map_triggered();
    void on_actionSave_map_as_triggered();
    void on_actionSave_submap_triggered();
    void on_actionSave_submap_as_triggered();
    void on_actionSubmap_strip_toggled(bool checked);
    void on_actionQuit_triggered();

    void on_actionTexturesImport_triggered();
    void on_actionTexturesExport_triggered();
    void on_actionTexturesAppend_triggered();
    void on_pushMapCenter_clicked();
    void on_scrollMapH_sliderMoved(int position);
    void on_scrollMapV_sliderMoved(int position);

    void on_actionSelectAll_triggered();
    void on_actionDeselect_triggered();
    void on_actionCut_triggered();
    void on_actionCopy_triggered();
    void on_actionPaste_triggered();
    void on_actionDelete_triggered();
    void on_actionAlign_triggered();
    void on_actionRotatePlus90_triggered();
    void on_actionRotateMinus90_triggered();
    void on_actionRotateFree_triggered();
    void on_actionFlipHorizontal_triggered();
    void on_actionFlipVertical_triggered();
    void on_actionScaleDouble_triggered();
    void on_actionScaleHalf_triggered();
    void on_actionScaleFree_triggered();
    void on_actionSplit2_triggered();
    void on_actionSplit3_triggered();
    void on_actionLayerAttach_triggered();
    void on_actionLayerDetach_triggered();
    void on_actionLayerSelectAll_triggered();
    void on_actionLayerDeselectAll_triggered();
    void on_actionMerge_triggered();
    void on_actionCollapse_triggered();
    void on_actionGenerateStaircase_triggered();

    void on_actionUndo_triggered();
    void on_actionRedo_triggered();

    void on_actionAbout_triggered();
    void on_actionAboutQt_triggered();

    void on_pushViewportReset_clicked();
    void on_comboGlowmapArea_currentIndexChanged(int index);
    void on_comboGlowmapSize_currentIndexChanged(int index);
    void on_spinEditorFloor_valueChanged(double arg1);
    void on_pushRendererGlowmapRebuild_clicked();

private:
    void on_comboTagsList_lineEdit_returnPressed();
    void on_comboPathsList_lineEdit_returnPressed();

    static constexpr int UNDO_MAX = 50;
    QList<MapState> undoHistory;
    int undoIndex;
    QTimer * undoDebounceTimer;

    void applyUndoState();
    void updateUndoActions();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
