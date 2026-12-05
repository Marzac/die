/**
    WALLER
    Map editor for the DIE engine
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    staircase generator dialog
*/

#include "dlgstaircase.h"
#include "wdgsurfaceedit.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

/*****************************************************************************/
static QDoubleSpinBox * newLengthSpin(double value)
{
    auto * spin = new QDoubleSpinBox;
    spin->setRange(0.0, 16384.0);
    spin->setSingleStep(0.25);
    spin->setValue(value);
    return spin;
}

DlgStaircase::DlgStaircase(uint16_t texId, QWidget * parent) :
    QDialog(parent),
    surfaces{}
{
    setWindowTitle("Generate staircase");

    for (Surface & s : surfaces) {
        s.id = texId;
        s.scaleX = 8.0f;
        s.scaleY = 8.0f;
    }

    auto * form = new QFormLayout;
    spinPan = new QDoubleSpinBox;
    spinPan->setRange(-360.0, 360.0);
    spinPan->setSingleStep(15.0);
    form->addRow("Pan:", spinPan);

    spinHeight = newLengthSpin(16.0);
    form->addRow("Height:", spinHeight);
    spinWidth = newLengthSpin(8.0);
    form->addRow("Width:", spinWidth);
    spinLength = newLengthSpin(16.0);
    form->addRow("Length:", spinLength);

    spinSteps = new QSpinBox;
    spinSteps->setRange(1, 1024);
    spinSteps->setValue(8);
    form->addRow("Steps:", spinSteps);

    checkFloor = new QCheckBox("Floor around");
    form->addRow("", checkFloor);
    checkCeiling = new QCheckBox("Ceiling around");
    form->addRow("", checkCeiling);

    comboSurface = new QComboBox;
    comboSurface->addItems({"Step fall", "Step top", "Sides", "Floor", "Ceiling"});
    form->addRow("Surface:", comboSurface);

    wdgSurface = new WdgSurfaceEdit;
    wdgSurface->setFixedSize(168, 340);

    auto * buttons = new QDialogButtonBox;
    QPushButton * pushGenerate = buttons->addButton("Generate", QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Close);

    auto * layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(wdgSurface, 0, Qt::AlignHCenter);
    layout->addWidget(buttons);
    layout->setSizeConstraint(QLayout::SetFixedSize);

    connect(comboSurface, &QComboBox::currentIndexChanged, this, &DlgStaircase::showSurface);
    connect(wdgSurface, &WdgSurfaceEdit::surfaceChanged, this, [this](const Surface & s) {
        surfaces[comboSurface->currentIndex()] = s;
    });
    connect(pushGenerate, &QPushButton::clicked, this, &DlgStaircase::generate);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);

    showSurface();
}

/*****************************************************************************/
StaircaseParams DlgStaircase::params() const
{
    StaircaseParams p{};
    p.pan = (float) spinPan->value();
    p.height = (float) spinHeight->value();
    p.width = (float) spinWidth->value();
    p.length = (float) spinLength->value();
    p.steps = spinSteps->value();
    p.floor = checkFloor->isChecked();
    p.ceiling = checkCeiling->isChecked();
    for (int i = 0; i < STAIRCASE_SURFACES_COUNT; i++)
        p.surfaces[i] = surfaces[i];
    return p;
}

void DlgStaircase::setTextureID(uint16_t id)
{
    wdgSurface->setTextureID(id);
}

void DlgStaircase::showSurface()
{
    wdgSurface->setSurface(&surfaces[comboSurface->currentIndex()]);
}
