/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    staircase generator dialog
*/

#ifndef DLGSTAIRCASE_H
#define DLGSTAIRCASE_H

#include "tools.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QSpinBox;
class WdgSurfaceEdit;

class DlgStaircase : public QDialog
{
    Q_OBJECT

public:
    explicit DlgStaircase(uint16_t texId, QWidget * parent = nullptr);

    StaircaseParams params() const;
    void setTextureID(uint16_t id);

signals:
    void generate();

private:
    void showSurface();

    QDoubleSpinBox * spinPan;
    QDoubleSpinBox * spinHeight;
    QDoubleSpinBox * spinWidth;
    QDoubleSpinBox * spinLength;
    QSpinBox * spinSteps;
    QCheckBox * checkFloor;
    QCheckBox * checkCeiling;
    QComboBox * comboSurface;
    WdgSurfaceEdit * wdgSurface;

    Surface surfaces[STAIRCASE_SURFACES_COUNT];
};

#endif // DLGSTAIRCASE_H
