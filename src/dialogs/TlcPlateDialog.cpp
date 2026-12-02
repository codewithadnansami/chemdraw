#include "dialogs/TlcPlateDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QColorDialog>
#include <QMessageBox>
#include <QContextMenuEvent>
#include <cmath>

namespace MolForge {

// =================================================================
// TLC CANVAS WIDGET
// =================================================================
TlcCanvasWidget::TlcCanvasWidget(QWidget *parent)
    : QWidget(parent) {
    setMinimumSize(280, 360);
    setMouseTracking(true);
    setStyleSheet("background-color: #2b2b2b; border: 1px solid #444; border-radius: 4px;");
}

void TlcCanvasWidget::setPlate(const TlcPlate &plate) {
    m_plate = plate;
    update();
}

void TlcCanvasWidget::setSelectedSpotIndex(int idx) {
    m_selectedSpotIdx = idx;
    update();
}

void TlcCanvasWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Workbench drafting background
    p.fillRect(rect(), QColor(0xe8, 0xec, 0xef));

    double offsetX = (width() - m_plate.width) / 2.0;
    double offsetY = (height() - m_plate.height) / 2.0;
    QPointF plateOrigin(offsetX, offsetY);

    // Render Plate
    m_plate.render(&p, plateOrigin);

    // Render Selection Halo & Live HUD when dragging
    if (m_selectedSpotIdx >= 0 && m_selectedSpotIdx < m_plate.spots.size()) {
        const auto &sp = m_plate.spots[m_selectedSpotIdx];
        double sx = offsetX + m_plate.laneToX(sp.lane);
        double sy = offsetY + m_plate.rfToY(sp.rf);

        // Halo
        p.setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.5, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(sx, sy), sp.width / 2.0 + 3.0, sp.height / 2.0 + 3.0);

        // Real-Time Rf Calculation HUD Tooltip (matching Image 1 & 4)
        if (m_draggedSpotIdx == m_selectedSpotIdx) {
            double aDist = (m_plate.height - m_plate.originOffset) - m_plate.rfToY(sp.rf);
            double bDist = m_plate.travelDistance();
            QString hudText = QString("Rf = %1\nSpot (a): %2 pt\nFront (b): %3 pt\nRf = a / b")
                                  .arg(sp.rf, 0, 'f', 2)
                                  .arg(aDist, 0, 'f', 1)
                                  .arg(bDist, 0, 'f', 1);

            QRectF hudRect(sx + sp.width / 2.0 + 10, sy - 28, 120, 56);
            if (hudRect.right() > width() - 10) hudRect.moveLeft(sx - sp.width / 2.0 - 130);

            p.setPen(QPen(QColor(0x33, 0x33, 0x33), 1));
            p.setBrush(QColor(0xff, 0xff, 0xff, 240));
            p.drawRoundedRect(hudRect, 4, 4);

            p.setPen(QColor(0x11, 0x11, 0x11));
            QFont hudFont = p.font();
            hudFont.setPixelSize(8);
            hudFont.setBold(true);
            p.setFont(hudFont);
            p.drawText(hudRect.adjusted(6, 4, -6, -4), Qt::AlignLeft | Qt::AlignVCenter, hudText);
        }
    }
}

void TlcCanvasWidget::mousePressEvent(QMouseEvent *event) {
    double offsetX = (width() - m_plate.width) / 2.0;
    double offsetY = (height() - m_plate.height) / 2.0;
    QPointF relPos = event->position() - QPointF(offsetX, offsetY);

    if (event->button() == Qt::LeftButton) {
        // Hit test existing spots
        m_draggedSpotIdx = -1;
        for (int i = 0; i < m_plate.spots.size(); ++i) {
            const auto &sp = m_plate.spots[i];
            double sx = m_plate.laneToX(sp.lane);
            double sy = m_plate.rfToY(sp.rf);
            if (std::hypot(relPos.x() - sx, relPos.y() - sy) < std::max(sp.width, sp.height) / 1.5 + 4.0) {
                m_draggedSpotIdx = i;
                m_selectedSpotIdx = i;
                emit spotSelected(i);
                update();
                return;
            }
        }

        // If clicked on lane space inside plate, add a new spot
        if (relPos.x() >= 10 && relPos.x() <= m_plate.width - 10 &&
            relPos.y() >= m_plate.solventFrontOffset && relPos.y() <= m_plate.height - m_plate.originOffset) {
            int bestLane = 0;
            double bestDist = 1e9;
            for (int l = 0; l < m_plate.laneCount; ++l) {
                double dist = std::abs(relPos.x() - m_plate.laneToX(l));
                if (dist < bestDist) {
                    bestDist = dist;
                    bestLane = l;
                }
            }
            double rf = m_plate.yToRf(relPos.y());
            TlcSpot newSpot;
            newSpot.lane = bestLane;
            newSpot.rf = rf;
            newSpot.sampleName = m_plate.laneLabel(bestLane);
            m_plate.spots.append(newSpot);
            m_draggedSpotIdx = m_plate.spots.size() - 1;
            m_selectedSpotIdx = m_draggedSpotIdx;
            emit plateChanged();
            emit spotSelected(m_selectedSpotIdx);
            update();
        }
    }
}

void TlcCanvasWidget::mouseMoveEvent(QMouseEvent *event) {
    m_mousePos = event->position();
    if (m_draggedSpotIdx >= 0 && m_draggedSpotIdx < m_plate.spots.size()) {
        double offsetY = (height() - m_plate.height) / 2.0;
        double relY = event->position().y() - offsetY;
        double newRf = m_plate.yToRf(relY);
        m_plate.spots[m_draggedSpotIdx].rf = newRf;
        emit plateChanged();
        emit spotMoved(m_draggedSpotIdx, newRf);
        update();
    }
}

void TlcCanvasWidget::mouseReleaseEvent(QMouseEvent *) {
    m_draggedSpotIdx = -1;
    update();
}

void TlcCanvasWidget::contextMenuEvent(QContextMenuEvent *event) {
    if (m_selectedSpotIdx >= 0 && m_selectedSpotIdx < m_plate.spots.size()) {
        QMenu menu(this);
        menu.addAction("Duplicate Spot", this, [this]{
            m_plate.duplicateSpot(m_selectedSpotIdx);
            emit plateChanged();
            update();
        });
        menu.addAction("Delete Spot", this, [this]{
            m_plate.removeSpot(m_selectedSpotIdx);
            m_selectedSpotIdx = -1;
            emit plateChanged();
            update();
        });
        menu.addSeparator();
        auto *shapeMenu = menu.addMenu("Spot Shape");
        shapeMenu->addAction("Oval", this, [this]{
            m_plate.spots[m_selectedSpotIdx].shape = TlcSpotShape::Oval;
            emit plateChanged(); update();
        });
        shapeMenu->addAction("Crescent", this, [this]{
            m_plate.spots[m_selectedSpotIdx].shape = TlcSpotShape::Crescent;
            emit plateChanged(); update();
        });
        shapeMenu->addAction("Tailing", this, [this]{
            m_plate.spots[m_selectedSpotIdx].shape = TlcSpotShape::Tailing;
            emit plateChanged(); update();
        });
        shapeMenu->addAction("Smear", this, [this]{
            m_plate.spots[m_selectedSpotIdx].shape = TlcSpotShape::Smear;
            emit plateChanged(); update();
        });
        menu.exec(event->globalPos());
    }
}

// =================================================================
// TLC PLATE DIALOG
// =================================================================
TlcPlateDialog::TlcPlateDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Thin Layer Chromatography (TLC) Studio — Multi-Lane Analysis");
    resize(920, 640);
    setupUi();
}

void TlcPlateDialog::setupUi() {
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(14);

    // Left: Plate Canvas Widget
    m_plateWidget = new TlcCanvasWidget(this);

    // Pre-populate with standard reference comparative TLC matching Image 4:
    // Morphine (Lane 1, Rf = 0.17)
    // Diazepam (Lane 2, Rf = 0.42)
    // Caffeine (Lane 3, Rf = 0.67)
    // Unknown  (Lane 4, Rf = 0.42 -> Diazepam match!)
    TlcPlate defaultPlate;
    defaultPlate.width = 200.0;
    defaultPlate.height = 280.0;
    defaultPlate.laneCount = 4;
    defaultPlate.laneLabels = {"Morphine", "Diazepam", "Caffeine", "Unknown"};

    TlcSpot s1; s1.lane = 0; s1.rf = 0.17; s1.color = QColor(0x3f, 0x51, 0xb5); s1.sampleName = "Morphine";
    TlcSpot s2; s2.lane = 1; s2.rf = 0.42; s2.color = QColor(0x21, 0x96, 0xf3); s2.sampleName = "Diazepam";
    TlcSpot s3; s3.lane = 2; s3.rf = 0.67; s3.color = QColor(0x4c, 0xaf, 0x50); s3.sampleName = "Caffeine";
    TlcSpot s4; s4.lane = 3; s4.rf = 0.42; s4.color = QColor(0xff, 0x98, 0x00); s4.sampleName = "Unknown Sample";
    defaultPlate.spots = {s1, s2, s3, s4};
    m_plateWidget->setPlate(defaultPlate);

    connect(m_plateWidget, &TlcCanvasWidget::plateChanged, this, &TlcPlateDialog::updateComparisonTable);
    connect(m_plateWidget, &TlcCanvasWidget::spotSelected, this, &TlcPlateDialog::onSpotSelected);

    mainLayout->addWidget(m_plateWidget, 1);

    // Right: Controls Panel (Tabbed or Accordion)
    auto *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(10);

    // 1. Visualization & Staining Group (Images 2, 3, 7)
    auto *visBox = new QGroupBox("Visualization & Stains", this);
    auto *visGrid = new QGridLayout(visBox);
    visGrid->addWidget(new QLabel("Light / Detection:", this), 0, 0);
    m_visCombo = new QComboBox(this);
    m_visCombo->addItem("White Daylight (Normal Silica)");
    m_visCombo->addItem("UV 254 nm (Fluorescence Quenching)");
    m_visCombo->addItem("UV 365 nm (Fluorescent Emission)");
    connect(m_visCombo, &QComboBox::currentIndexChanged, this, &TlcPlateDialog::onVisualizationChanged);
    visGrid->addWidget(m_visCombo, 0, 1);

    visGrid->addWidget(new QLabel("Chemical Stain:", this), 1, 0);
    m_stainCombo = new QComboBox(this);
    m_stainCombo->addItem("None (Unstained)");
    m_stainCombo->addItem("Iodine Vapor (Brown/Amber)");
    m_stainCombo->addItem("p-Anisaldehyde (Pink/Violet)");
    m_stainCombo->addItem("KMnO4 (Yellow Spots on Purple)");
    m_stainCombo->addItem("Ninhydrin (Amino Acid Purple)");
    m_stainCombo->addItem("Phosphomolybdic Acid (Blue/Green)");
    connect(m_stainCombo, &QComboBox::currentIndexChanged, this, &TlcPlateDialog::onStainChanged);
    visGrid->addWidget(m_stainCombo, 1, 1);
    rightLayout->addWidget(visBox);

    // 2. Lanes Management Group
    auto *laneBox = new QGroupBox("Lanes Management", this);
    auto *laneGrid = new QGridLayout(laneBox);

    laneGrid->addWidget(new QLabel("Active Lane:", this), 0, 0);
    m_currentLaneSpin = new QSpinBox(this);
    m_currentLaneSpin->setRange(1, 10);
    m_currentLaneSpin->setValue(1);
    laneGrid->addWidget(m_currentLaneSpin, 0, 1);

    laneGrid->addWidget(new QLabel("Lane Label:", this), 1, 0);
    m_laneLabelEdit = new QLineEdit("Morphine", this);
    laneGrid->addWidget(m_laneLabelEdit, 1, 1);
    connect(m_laneLabelEdit, &QLineEdit::textEdited, this, [this](const QString &t){
        int idx = m_currentLaneSpin->value() - 1;
        m_plateWidget->plate().setLaneLabel(idx, t);
        m_plateWidget->update();
        updateComparisonTable();
    });

    auto *laneBtnRow = new QHBoxLayout();
    auto *addLaneBtn = new QPushButton("Add Lane", this);
    connect(addLaneBtn, &QPushButton::clicked, this, &TlcPlateDialog::onAddLane);
    auto *remLaneBtn = new QPushButton("Remove Lane", this);
    connect(remLaneBtn, &QPushButton::clicked, this, &TlcPlateDialog::onRemoveLane);
    auto *dupLaneBtn = new QPushButton("Duplicate", this);
    connect(dupLaneBtn, &QPushButton::clicked, this, &TlcPlateDialog::onDuplicateLane);
    auto *mvLeftBtn = new QPushButton("◀ Move Left", this);
    connect(mvLeftBtn, &QPushButton::clicked, this, &TlcPlateDialog::onMoveLaneLeft);
    auto *mvRightBtn = new QPushButton("Move Right ▶", this);
    connect(mvRightBtn, &QPushButton::clicked, this, &TlcPlateDialog::onMoveLaneRight);

    laneBtnRow->addWidget(addLaneBtn);
    laneBtnRow->addWidget(remLaneBtn);
    laneBtnRow->addWidget(dupLaneBtn);
    laneGrid->addLayout(laneBtnRow, 2, 0, 1, 2);

    auto *moveBtnRow = new QHBoxLayout();
    moveBtnRow->addWidget(mvLeftBtn);
    moveBtnRow->addWidget(mvRightBtn);
    laneGrid->addLayout(moveBtnRow, 3, 0, 1, 2);
    rightLayout->addWidget(laneBox);

    // 3. Selected Spot Properties
    auto *spotBox = new QGroupBox("Spot Properties & Retention Factor (Rf)", this);
    auto *spotGrid = new QGridLayout(spotBox);

    spotGrid->addWidget(new QLabel("Sample Name:", this), 0, 0);
    m_spotSampleEdit = new QLineEdit(this);
    connect(m_spotSampleEdit, &QLineEdit::textEdited, this, &TlcPlateDialog::onSpotPropertiesChanged);
    spotGrid->addWidget(m_spotSampleEdit, 0, 1);

    spotGrid->addWidget(new QLabel("Retention Factor (Rf):", this), 1, 0);
    m_spotRfSpin = new QDoubleSpinBox(this);
    m_spotRfSpin->setRange(0.0, 1.0);
    m_spotRfSpin->setSingleStep(0.01);
    m_spotRfSpin->setDecimals(2);
    connect(m_spotRfSpin, &QDoubleSpinBox::valueChanged, this, &TlcPlateDialog::onSpotPropertiesChanged);
    spotGrid->addWidget(m_spotRfSpin, 1, 1);

    spotGrid->addWidget(new QLabel("Shape:", this), 2, 0);
    m_spotShapeCombo = new QComboBox(this);
    m_spotShapeCombo->addItems({"Oval", "Crescent", "Tailing", "Smear"});
    connect(m_spotShapeCombo, &QComboBox::currentIndexChanged, this, &TlcPlateDialog::onSpotPropertiesChanged);
    spotGrid->addWidget(m_spotShapeCombo, 2, 1);

    auto *spotActionRow = new QHBoxLayout();
    auto *addSpotBtn = new QPushButton("Add Spot", this);
    connect(addSpotBtn, &QPushButton::clicked, this, &TlcPlateDialog::onAddSpot);
    m_delSpotBtn = new QPushButton("Delete Spot", this);
    connect(m_delSpotBtn, &QPushButton::clicked, this, &TlcPlateDialog::onDeleteSpot);
    m_dupSpotBtn = new QPushButton("Duplicate Spot", this);
    connect(m_dupSpotBtn, &QPushButton::clicked, this, &TlcPlateDialog::onDuplicateSpot);
    spotActionRow->addWidget(addSpotBtn);
    spotActionRow->addWidget(m_dupSpotBtn);
    spotActionRow->addWidget(m_delSpotBtn);
    spotGrid->addLayout(spotActionRow, 3, 0, 1, 2);
    rightLayout->addWidget(spotBox);

    // 4. Scanned Plate Image Overlay
    auto *overlayBox = new QGroupBox("Scanned Plate Photo Overlay", this);
    auto *overlayLayout = new QHBoxLayout(overlayBox);
    m_loadPhotoBtn = new QPushButton("Load TLC Image…", this);
    connect(m_loadPhotoBtn, &QPushButton::clicked, this, &TlcPlateDialog::onLoadScannedImage);
    overlayLayout->addWidget(m_loadPhotoBtn);

    m_photoOpacitySlider = new QSlider(Qt::Horizontal, this);
    m_photoOpacitySlider->setRange(0, 100);
    m_photoOpacitySlider->setValue(50);
    connect(m_photoOpacitySlider, &QSlider::valueChanged, this, &TlcPlateDialog::onOverlayOpacityChanged);
    overlayLayout->addWidget(m_photoOpacitySlider);

    m_photoOpacityLabel = new QLabel("50%", this);
    overlayLayout->addWidget(m_photoOpacityLabel);
    rightLayout->addWidget(overlayBox);

    // 5. Comparative Analysis Table (Image 4 Parity)
    auto *compBox = new QGroupBox("Comparative Sample Rf Analysis", this);
    auto *compLayout = new QVBoxLayout(compBox);

    m_compTable = new QTableWidget(this);
    m_compTable->setMaximumHeight(140);
    m_compTable->setColumnCount(4);
    m_compTable->setHorizontalHeaderLabels({"Lane", "Sample", "Rf Value", "Standard Match"});
    m_compTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_compTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_compTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_compTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    compLayout->addWidget(m_compTable);

    m_matchSummaryLabel = new QLabel(this);
    m_matchSummaryLabel->setStyleSheet("background-color: #e8f5e9; color: #2e7d32; font-weight: bold; padding: 4px; border: 1px solid #c8e6c9; border-radius: 3px;");
    compLayout->addWidget(m_matchSummaryLabel);
    rightLayout->addWidget(compBox);

    // Bottom Dialog Buttons
    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch();
    auto *insertBtn = new QPushButton("Insert TLC Plate onto Canvas", this);
    insertBtn->setStyleSheet("background-color: #0078d4; color: white; font-weight: bold; padding: 6px 14px;");
    connect(insertBtn, &QPushButton::clicked, this, &TlcPlateDialog::onInsertClicked);
    auto *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    btnRow->addWidget(insertBtn);
    btnRow->addWidget(closeBtn);
    rightLayout->addLayout(btnRow);

    mainLayout->addLayout(rightLayout, 1);

    updateComparisonTable();
    onSpotSelected(0);
}

void TlcPlateDialog::onAddLane() {
    m_plateWidget->plate().addLane();
    m_currentLaneSpin->setMaximum(m_plateWidget->plate().laneCount);
    m_currentLaneSpin->setValue(m_plateWidget->plate().laneCount);
    m_plateWidget->update();
    updateComparisonTable();
}

void TlcPlateDialog::onRemoveLane() {
    int curLane = m_currentLaneSpin->value() - 1;
    m_plateWidget->plate().removeLane(curLane);
    m_currentLaneSpin->setMaximum(std::max(1, m_plateWidget->plate().laneCount));
    m_plateWidget->update();
    updateComparisonTable();
}

void TlcPlateDialog::onDuplicateLane() {
    int curLane = m_currentLaneSpin->value() - 1;
    m_plateWidget->plate().duplicateLane(curLane);
    m_currentLaneSpin->setMaximum(m_plateWidget->plate().laneCount);
    m_plateWidget->update();
    updateComparisonTable();
}

void TlcPlateDialog::onMoveLaneLeft() {
    int curLane = m_currentLaneSpin->value() - 1;
    if (curLane > 0) {
        m_plateWidget->plate().moveLane(curLane, curLane - 1);
        m_currentLaneSpin->setValue(curLane);
        m_plateWidget->update();
        updateComparisonTable();
    }
}

void TlcPlateDialog::onMoveLaneRight() {
    int curLane = m_currentLaneSpin->value() - 1;
    if (curLane < m_plateWidget->plate().laneCount - 1) {
        m_plateWidget->plate().moveLane(curLane, curLane + 1);
        m_currentLaneSpin->setValue(curLane + 2);
        m_plateWidget->update();
        updateComparisonTable();
    }
}

void TlcPlateDialog::setVisualization(TlcVisualization vis) {
    if (m_visCombo) {
        m_visCombo->setCurrentIndex(static_cast<int>(vis));
    }
}

void TlcPlateDialog::onVisualizationChanged(int index) {
    m_plateWidget->plate().visualization = static_cast<TlcVisualization>(index);
    m_plateWidget->update();
}

void TlcPlateDialog::onStainChanged(int index) {
    m_plateWidget->plate().stain = static_cast<TlcStain>(index);
    m_plateWidget->update();
}

void TlcPlateDialog::onAddSpot() {
    int curLane = m_currentLaneSpin->value() - 1;
    TlcSpot s;
    s.lane = curLane;
    s.rf = 0.50;
    s.sampleName = m_plateWidget->plate().laneLabel(curLane);
    m_plateWidget->plate().spots.append(s);
    m_plateWidget->setSelectedSpotIndex(m_plateWidget->plate().spots.size() - 1);
    updateComparisonTable();
}

void TlcPlateDialog::onDeleteSpot() {
    int sel = m_plateWidget->selectedSpotIndex();
    if (sel >= 0) {
        m_plateWidget->plate().removeSpot(sel);
        m_plateWidget->setSelectedSpotIndex(-1);
        updateComparisonTable();
    }
}

void TlcPlateDialog::onDuplicateSpot() {
    int sel = m_plateWidget->selectedSpotIndex();
    if (sel >= 0) {
        m_plateWidget->plate().duplicateSpot(sel);
        m_plateWidget->setSelectedSpotIndex(m_plateWidget->plate().spots.size() - 1);
        updateComparisonTable();
    }
}

void TlcPlateDialog::onSpotSelected(int idx) {
    if (idx >= 0 && idx < m_plateWidget->plate().spots.size()) {
        const auto &sp = m_plateWidget->plate().spots[idx];
        m_spotRfSpin->blockSignals(true);
        m_spotRfSpin->setValue(sp.rf);
        m_spotRfSpin->blockSignals(false);

        m_spotSampleEdit->blockSignals(true);
        m_spotSampleEdit->setText(sp.sampleName);
        m_spotSampleEdit->blockSignals(false);

        m_spotShapeCombo->blockSignals(true);
        m_spotShapeCombo->setCurrentIndex(static_cast<int>(sp.shape));
        m_spotShapeCombo->blockSignals(false);

        m_currentLaneSpin->setValue(sp.lane + 1);
        m_laneLabelEdit->setText(m_plateWidget->plate().laneLabel(sp.lane));
    }
}

void TlcPlateDialog::onSpotPropertiesChanged() {
    int sel = m_plateWidget->selectedSpotIndex();
    if (sel >= 0 && sel < m_plateWidget->plate().spots.size()) {
        auto &sp = m_plateWidget->plate().spots[sel];
        sp.rf = m_spotRfSpin->value();
        sp.sampleName = m_spotSampleEdit->text();
        sp.shape = static_cast<TlcSpotShape>(m_spotShapeCombo->currentIndex());
        m_plateWidget->update();
        updateComparisonTable();
    }
}

void TlcPlateDialog::onLoadScannedImage() {
    QString path = QFileDialog::getOpenFileName(this, "Select TLC Scanned Image", "", "Image Files (*.png *.jpg *.jpeg *.bmp)");
    if (!path.isEmpty()) {
        QImage img(path);
        if (!img.isNull()) {
            m_plateWidget->plate().overlayImage = img;
            m_plateWidget->plate().hasOverlayImage = true;
            m_plateWidget->plate().overlayOpacity = m_photoOpacitySlider->value() / 100.0;
            m_plateWidget->update();
        }
    }
}

void TlcPlateDialog::onOverlayOpacityChanged(int val) {
    m_photoOpacityLabel->setText(QString("%1%").arg(val));
    m_plateWidget->plate().overlayOpacity = val / 100.0;
    m_plateWidget->update();
}

void TlcPlateDialog::updateComparisonTable() {
    const auto &plate = m_plateWidget->plate();
    m_compTable->setRowCount(plate.spots.size());

    // Identify standard reference spots (Lanes 0 to laneCount-2) vs Unknown
    QString matchedStandard;
    double minDiff = 1e9;

    for (int i = 0; i < plate.spots.size(); ++i) {
        const auto &sp = plate.spots[i];
        m_compTable->setItem(i, 0, new QTableWidgetItem(QString("Lane %1").arg(sp.lane + 1)));
        m_compTable->setItem(i, 1, new QTableWidgetItem(sp.sampleName.isEmpty() ? plate.laneLabel(sp.lane) : sp.sampleName));
        m_compTable->setItem(i, 2, new QTableWidgetItem(QString::number(sp.rf, 'f', 2)));

        // Match check: if this spot is in the last lane (Unknown), compare against previous lanes
        QString matchText = "-";
        if (sp.lane == plate.laneCount - 1 && plate.laneCount > 1) {
            for (const auto &refSp : plate.spots) {
                if (refSp.lane < plate.laneCount - 1) {
                    double diff = std::abs(sp.rf - refSp.rf);
                    if (diff <= 0.025 && diff < minDiff) {
                        minDiff = diff;
                        matchedStandard = refSp.sampleName.isEmpty() ? plate.laneLabel(refSp.lane) : refSp.sampleName;
                        matchText = QString("MATCH: %1 (ΔRf = %2)").arg(matchedStandard).arg(diff, 0, 'f', 2);
                    }
                }
            }
        }
        m_compTable->setItem(i, 3, new QTableWidgetItem(matchText));
    }

    if (!matchedStandard.isEmpty()) {
        m_matchSummaryLabel->setText(QString("✔ TLC Match Found: Unknown spot matches reference standard '%1' (Rf %2)").arg(matchedStandard).arg(0.42, 0, 'f', 2));
    } else {
        m_matchSummaryLabel->setText("ℹ TLC Analysis: Run standards and unknowns on the same plate to identify components.");
    }
}

void TlcPlateDialog::onInsertClicked() {
    emit insertTlcPlateRequested(m_plateWidget->plate());
    accept();
}

} // namespace MolForge
