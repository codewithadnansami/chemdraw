#include "dialogs/HelmEditorDialog.h"
#include "commands/UndoCommands.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QSplitter>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QWheelEvent>
#include <QGroupBox>
#include <QMessageBox>
#include <cmath>

namespace MolForge {

// =============================================================================
// HelmBeadCanvas Implementation
// =============================================================================
HelmBeadCanvas::HelmBeadCanvas(QWidget *parent)
    : QWidget(parent) {
    setMinimumSize(600, 320);
    setStyleSheet("background-color: #ffffff;");
}

void HelmBeadCanvas::setGraph(const BiopolymerGraph &graph) {
    m_graph = graph;
    update();
}

void HelmBeadCanvas::wheelEvent(QWheelEvent *event) {
    if (event->angleDelta().y() > 0) {
        m_zoom = std::min(3.0, m_zoom * 1.1);
    } else {
        m_zoom = std::max(0.4, m_zoom / 1.1);
    }
    update();
}

void HelmBeadCanvas::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    // Fill clean white background
    painter.fillRect(rect(), Qt::white);

    if (m_graph.beads.isEmpty()) {
        painter.setPen(QColor(0x95, 0xa5, 0xa6));
        QFont f("Helvetica", 12, QFont::Normal);
        painter.setFont(f);
        painter.drawText(rect(), Qt::AlignCenter, "Enter a biopolymer sequence (HELM, BILN, or FASTA) to view monomer beads.");
        return;
    }

    painter.save();
    painter.translate(30, 60);
    painter.scale(m_zoom, m_zoom);

    // 1. Draw Links First (behind beads)
    for (const auto &link : m_graph.links) {
        const auto *b1 = m_graph.findBead(link.fromBeadId);
        const auto *b2 = m_graph.findBead(link.toBeadId);
        if (!b1 || !b2) continue;

        if (link.linkType == "Backbone") {
            painter.setPen(QPen(QColor(0x7f, 0x8c, 0x8d), 1.8));
            painter.drawLine(b1->pos, b2->pos);
        } else if (link.linkType == "Disulfide") {
            // ChemDraw+ style right-angle or curved bridge connector (Image 9)
            painter.setPen(QPen(QColor(0x5c, 0x6b, 0xc0), 2.2));
            painter.setBrush(Qt::NoBrush);

            double midY = (b1->pos.y() + b2->pos.y()) / 2.0;
            QPainterPath p;
            p.moveTo(b1->pos);
            if (std::abs(b1->pos.y() - b2->pos.y()) < 5.0) {
                // Intrachain disulfide loop: arc below or above
                double loopOffset = (b1->chainIndex == 0) ? -28.0 : 28.0;
                p.cubicTo(QPointF(b1->pos.x(), b1->pos.y() + loopOffset),
                          QPointF(b2->pos.x(), b2->pos.y() + loopOffset),
                          b2->pos);
            } else {
                // Interchain right-angle connector (Image 9 Parity)
                p.lineTo(b1->pos.x(), midY);
                p.lineTo(b2->pos.x(), midY);
                p.lineTo(b2->pos);
            }
            painter.drawPath(p);
        } else if (link.linkType == "HydrogenBond") {
            painter.setPen(QPen(QColor(0xe6, 0x7e, 0x22), 1.5, Qt::DashLine));
            painter.drawLine(b1->pos, b2->pos);
        }
    }

    // 2. Terminal Markers ("H-" and "-OH")
    QFont termFont("Helvetica", 9, QFont::Bold);
    painter.setFont(termFont);
    painter.setPen(QColor(0x7f, 0x8c, 0x8d));

    // Group beads by chain
    QMap<int, QList<BiopolymerBead>> chains;
    for (const auto &b : m_graph.beads) {
        chains[b.chainIndex].append(b);
    }
    for (auto it = chains.begin(); it != chains.end(); ++it) {
        const auto &list = it.value();
        if (!list.isEmpty()) {
            QPointF startP = list.first().pos;
            QPointF endP = list.last().pos;
            painter.drawText(QPointF(startP.x() - 25, startP.y() + 4), "H-");
            painter.drawText(QPointF(endP.x() + 16, endP.y() + 4), "-OH");
        }
    }

    // 3. Draw Monomer Beads
    double radius = 12.0;
    QFont beadFont("Helvetica", 9, QFont::Bold);
    painter.setFont(beadFont);

    for (const auto &bead : m_graph.beads) {
        QRectF beadRect(bead.pos.x() - radius, bead.pos.y() - radius, radius * 2.0, radius * 2.0);

        // Bead circle with vibrant residue color
        painter.setBrush(bead.color);
        painter.setPen(QPen(Qt::white, 1.4));
        painter.drawEllipse(beadRect);

        // Letter label
        painter.setPen(Qt::white);
        painter.drawText(beadRect, Qt::AlignCenter, bead.code);
    }

    painter.restore();
}

// =============================================================================
// HelmEditorDialog Implementation
// =============================================================================
HelmEditorDialog::HelmEditorDialog(ChemCanvas *canvas, QWidget *parent)
    : QDialog(parent), m_canvas(canvas) {
    setWindowTitle("HELM Editor — Signals ChemDraw Biopolymer Studio");
    resize(1020, 580);
    setupUi();
    onSequenceChanged();
}

void HelmEditorDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    // -------------------------------------------------------------------------
    // LEFT SIDEBAR (Controls & Input)
    // -------------------------------------------------------------------------
    auto *leftPanel = new QWidget();
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 8, 0);
    leftLayout->setSpacing(6);
    leftPanel->setFixedWidth(350);

    // 1. Top tabs: Favorites, Peptide, DNA/RNA (Image 9)
    m_categoryBar = new QTabBar();
    m_categoryBar->addTab("Favorites");
    m_categoryBar->addTab("Peptide");
    m_categoryBar->addTab("DNA/RNA");
    m_categoryBar->setCurrentIndex(1); // Default to Peptide
    leftLayout->addWidget(m_categoryBar);

    // 2. Quick Residue Palette Buttons
    m_paletteWidget = new QWidget();
    auto *paletteGrid = new QGridLayout(m_paletteWidget);
    paletteGrid->setContentsMargins(2, 2, 2, 2);
    paletteGrid->setSpacing(3);

    QStringList quickAAs = {"A", "C", "D", "E", "F", "G", "H", "I", "K", "L",
                            "M", "N", "P", "Q", "R", "S", "T", "V", "W", "Y"};
    auto &engine = BiopolymerEngine::instance();
    for (int i = 0; i < quickAAs.size(); ++i) {
        QString aa = quickAAs[i];
        auto *btn = new QPushButton(aa);
        btn->setFixedSize(30, 26);
        QColor col = engine.getMonomerColor(aa);
        btn->setStyleSheet(QString("background-color: %1; color: white; font-weight: bold; border-radius: 4px;")
                               .arg(col.name()));
        connect(btn, &QPushButton::clicked, this, [this, aa]{ onQuickMonomerClicked(aa); });
        paletteGrid->addWidget(btn, i / 5, i % 5);
    }
    leftLayout->addWidget(m_paletteWidget);

    // 3. View Switch Tabs: "Blob/Chem" and "Text" (Image 9)
    m_viewTabBar = new QTabBar();
    m_viewTabBar->addTab("Blob/Chem");
    m_viewTabBar->addTab("Text");
    m_viewTabBar->setCurrentIndex(1); // Default to Text view
    leftLayout->addWidget(m_viewTabBar);

    // 4. Text Editor Box
    m_sequenceEdit = new QTextEdit();
    m_sequenceEdit->setPlaceholderText("Enter HELM, BILN, or FASTA sequence...");
    m_sequenceEdit->setPlainText(BiopolymerEngine::getPresetInsulinBILN());
    m_sequenceEdit->setFont(QFont("Monospace", 10));
    m_sequenceEdit->setFixedHeight(120);
    connect(m_sequenceEdit, &QTextEdit::textChanged, this, &HelmEditorDialog::onSequenceChanged);
    leftLayout->addWidget(m_sequenceEdit);

    // 5. Sequence Type Selector & Options (Image 9)
    auto *formLayout = new QHBoxLayout();
    auto *lblType = new QLabel("Sequence type:");
    m_sequenceTypeCombo = new QComboBox();
    m_sequenceTypeCombo->addItems({"BILN", "HELM", "FASTA Peptide", "FASTA DNA", "FASTA RNA"});
    m_sequenceTypeCombo->setCurrentText("BILN");
    connect(m_sequenceTypeCombo, &QComboBox::currentTextChanged, this, &HelmEditorDialog::onSequenceChanged);
    formLayout->addWidget(lblType);
    formLayout->addWidget(m_sequenceTypeCombo, 1);
    leftLayout->addLayout(formLayout);

    m_compStrandCheck = new QCheckBox("Generate complementary strand");
    connect(m_compStrandCheck, &QCheckBox::toggled, this, &HelmEditorDialog::onSequenceChanged);
    leftLayout->addWidget(m_compStrandCheck);

    // 6. Action buttons (Clear & Insert)
    auto *rowBtns = new QHBoxLayout();
    auto *clearBtn = new QPushButton("Clear");
    connect(clearBtn, &QPushButton::clicked, this, &HelmEditorDialog::onClear);
    auto *insertBtn = new QPushButton("Insert");
    insertBtn->setStyleSheet("background-color: #27ae60; color: white; font-weight: bold; padding: 5px 12px;");
    connect(insertBtn, &QPushButton::clicked, this, &HelmEditorDialog::onInsertMonomerSequence);

    rowBtns->addWidget(clearBtn);
    rowBtns->addStretch();
    rowBtns->addWidget(insertBtn);
    leftLayout->addLayout(rowBtns);
    leftLayout->addStretch();

    splitter->addWidget(leftPanel);

    // -------------------------------------------------------------------------
    // RIGHT PANEL (Interactive Bead Visualization Canvas)
    // -------------------------------------------------------------------------
    auto *rightPanel = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(8, 0, 0, 0);
    rightLayout->setSpacing(6);

    auto *headerLayout = new QHBoxLayout();
    auto *titleLbl = new QLabel("Monomer Bead Chain Preview (Image 9 Parity)");
    titleLbl->setStyleSheet("font-weight: bold; font-size: 13px; color: #2c3e50;");
    m_statusLabel = new QLabel();
    m_statusLabel->setStyleSheet("color: #7f8c8d; font-size: 11px;");
    headerLayout->addWidget(titleLbl);
    headerLayout->addStretch();
    headerLayout->addWidget(m_statusLabel);
    rightLayout->addLayout(headerLayout);

    m_previewCanvas = new HelmBeadCanvas();
    auto *scrollArea = new QScrollArea();
    scrollArea->setWidget(m_previewCanvas);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet("QScrollArea { border: 1px solid #bdc3c7; background: white; }");
    rightLayout->addWidget(scrollArea, 1);

    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter, 1);

    // -------------------------------------------------------------------------
    // BOTTOM DIALOG BAR
    // -------------------------------------------------------------------------
    auto *bottomBar = new QHBoxLayout();
    auto *btnInsertSeq = new QPushButton("Insert as Monomer Sequence (Canvas Graphic)");
    btnInsertSeq->setStyleSheet("background-color: #2980b9; color: white; font-weight: bold; padding: 6px 14px;");
    connect(btnInsertSeq, &QPushButton::clicked, this, &HelmEditorDialog::onInsertMonomerSequence);

    auto *btnInsertMol = new QPushButton("Insert as Chemical Structure (Expanded 2D Molecule)");
    btnInsertMol->setStyleSheet("background-color: #8e44ad; color: white; font-weight: bold; padding: 6px 14px;");
    connect(btnInsertMol, &QPushButton::clicked, this, &HelmEditorDialog::onInsertChemicalStructure);

    auto *btnClose = new QPushButton("Close");
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);

    bottomBar->addWidget(btnInsertSeq);
    bottomBar->addWidget(btnInsertMol);
    bottomBar->addStretch();
    bottomBar->addWidget(btnClose);
    mainLayout->addLayout(bottomBar);
}

void HelmEditorDialog::onSequenceChanged() {
    QString text = m_sequenceEdit->toPlainText().trimmed();
    QString type = m_sequenceTypeCombo->currentText();
    bool genComp = m_compStrandCheck->isChecked();

    auto graph = BiopolymerEngine::instance().parseSequence(text, type, genComp);
    m_previewCanvas->setGraph(graph);

    int totalBeads = graph.beads.size();
    int disLinks = 0;
    for (const auto &l : graph.links) {
        if (l.linkType == "Disulfide") disLinks++;
    }

    m_statusLabel->setText(QString("%1 residue bead(s) | %2 disulfide bridge(s)").arg(totalBeads).arg(disLinks));
}

void HelmEditorDialog::onQuickMonomerClicked(const QString &code) {
    QString cur = m_sequenceEdit->toPlainText();
    if (!cur.isEmpty() && !cur.endsWith('-') && !cur.endsWith('\n')) {
        cur += "-";
    }
    cur += code;
    m_sequenceEdit->setPlainText(cur);
}

void HelmEditorDialog::onClear() {
    m_sequenceEdit->clear();
    m_previewCanvas->setGraph(BiopolymerGraph{});
    m_statusLabel->setText("Cleared");
}

void HelmEditorDialog::onInsertMonomerSequence() {
    if (!m_canvas) return;
    auto graph = m_previewCanvas->graph();
    if (graph.beads.isEmpty()) {
        QMessageBox::warning(this, "Empty Sequence", "Please enter a valid biopolymer sequence to insert.");
        return;
    }

    GraphicObject seqObj(0, GraphicObjectType::MonomerSequence);
    seqObj.setPosition(QPointF(120, 160));
    QStringList mList;
    for (const auto &b : graph.beads) mList.append(b.code);
    seqObj.setMonomers(mList);

    m_canvas->undoStack()->push(new AddGraphicObjectCommand(m_canvas->document(), seqObj));
    m_canvas->rebuildScene();
    accept();
}

void HelmEditorDialog::onInsertChemicalStructure() {
    if (!m_canvas) return;
    auto graph = m_previewCanvas->graph();
    if (graph.beads.isEmpty()) {
        QMessageBox::warning(this, "Empty Sequence", "Please enter a valid biopolymer sequence to expand.");
        return;
    }

    Molecule mol = BiopolymerEngine::instance().expandToMolecule(graph, m_canvas->standardBondLength());
    mol.translate(QPointF(150, 150));

    m_canvas->document()->addMolecule(mol);
    m_canvas->rebuildScene();
    accept();
}

} // namespace MolForge
