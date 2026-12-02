#include "dialogs/StructureLibraryDialog.h"
#include "chemistry/PeriodicTable.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPainter>
#include <QPainterPath>
#include <QClipboard>
#include <QGuiApplication>
#include <QMessageBox>
#include <cmath>

namespace MolForge {

// =============================================================================
// TemplatePreviewWidget Implementation
// =============================================================================
TemplatePreviewWidget::TemplatePreviewWidget(QWidget *parent)
    : QWidget(parent) {
    setMinimumSize(280, 240);
    setStyleSheet("background: white; border: 1px solid #bdc3c7; border-radius: 4px;");
}

void TemplatePreviewWidget::setItem(const ChemicalTemplateItem &item) {
    m_item = item;
    update();
}

void TemplatePreviewWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    painter.fillRect(rect(), Qt::white);

    if (m_item.molecule.atomCount() == 0) {
        painter.setPen(QColor(0x95, 0xa5, 0xa6));
        painter.drawText(rect(), Qt::AlignCenter, "Select a chemical structure template to preview.");
        return;
    }

    QRectF molBounds = m_item.molecule.boundingRect();
    if (molBounds.width() < 1.0) molBounds.setWidth(30.0);
    if (molBounds.height() < 1.0) molBounds.setHeight(30.0);

    // Add margin for brackets or labels
    molBounds.adjust(-25, -25, 25, 25);

    double scaleX = (width() - 40.0) / molBounds.width();
    double scaleY = (height() - 40.0) / molBounds.height();
    double scale = std::min({scaleX, scaleY, 1.4});

    painter.save();
    painter.translate(width() / 2.0, height() / 2.0);
    painter.scale(scale, scale);
    painter.translate(-molBounds.center());

    // 1. Draw Bonds
    for (const auto &b : m_item.molecule.bonds()) {
        const auto *a1 = m_item.molecule.atom(b.atom1Id());
        const auto *a2 = m_item.molecule.atom(b.atom2Id());
        if (!a1 || !a2) continue;

        QPointF p1 = a1->position();
        QPointF p2 = a2->position();
        QPointF v = p2 - p1;
        double len = std::hypot(v.x(), v.y());
        if (len < 0.1) continue;
        QPointF u = v / len;
        QPointF perp(-u.y(), u.x());

        if (b.order() == BondOrder::Single) {
            if (b.style() == BondStyle::Wedge) {
                QPolygonF poly;
                poly << p1 << (p2 + perp * 3.5) << (p2 - perp * 3.5);
                painter.setPen(Qt::NoPen);
                painter.setBrush(Qt::black);
                painter.drawPolygon(poly);
            } else if (b.style() == BondStyle::HashedWedge || b.style() == BondStyle::Hashed) {
                painter.setPen(QPen(Qt::black, 1.5, Qt::DashLine));
                painter.drawLine(p1, p2);
            } else {
                painter.setPen(QPen(Qt::black, 1.6, Qt::SolidLine, Qt::RoundCap));
                painter.drawLine(p1, p2);
            }
        } else if (b.order() == BondOrder::Double) {
            double offset = 2.4;
            painter.setPen(QPen(Qt::black, 1.6, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(p1 + perp * offset, p2 + perp * offset);
            painter.drawLine(p1 - perp * offset, p2 - perp * offset);
        } else if (b.order() == BondOrder::Triple) {
            double offset = 3.6;
            painter.setPen(QPen(Qt::black, 1.5, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(p1, p2);
            painter.drawLine(p1 + perp * offset, p2 + perp * offset);
            painter.drawLine(p1 - perp * offset, p2 - perp * offset);
        } else {
            painter.setPen(QPen(Qt::black, 1.6, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(p1, p2);
        }

        // Double bond stereolabel (E/Z)
        if (!b.stereoLabel().isEmpty()) {
            painter.save();
            QFont stereoFont("Helvetica", 9, QFont::Bold);
            stereoFont.setItalic(true);
            painter.setFont(stereoFont);
            painter.setPen(QColor(0x00, 0x50, 0xc8));
            QPointF mid = (p1 + p2) / 2.0 + perp * 10.0;
            painter.drawText(mid, b.stereoLabel());
            painter.restore();
        }
    }

    // 2. Draw Atoms
    QFont font("Helvetica", 10, QFont::Bold);
    QFontMetrics fm(font);
    painter.setFont(font);

    for (const auto &at : m_item.molecule.atoms()) {
        QPointF p = at.position();
        bool isSkeletal = (at.element() == "C" && m_item.molecule.connectedBonds(at.id()).size() > 0 &&
                           at.formalCharge() == 0 && at.customLabel().isEmpty());

        if (!isSkeletal) {
            QString lbl = !at.customLabel().isEmpty() ? at.customLabel() : at.element();
            int hCount = m_item.molecule.implicitHydrogens(at.id());
            if (hCount > 0 && at.element() != "C" && at.customLabel().isEmpty()) {
                lbl += "H";
                if (hCount > 1) lbl += QString::number(hCount);
            }

            QRect r = fm.boundingRect(lbl);
            QRectF bg(p.x() - r.width() / 2.0 - 2, p.y() - r.height() / 2.0 - 1, r.width() + 4, r.height() + 2);
            painter.setPen(Qt::NoPen);
            painter.setBrush(Qt::white);
            painter.drawRect(bg);

            QColor col = PeriodicTable::instance().elementColor(at.element());
            painter.setPen(col);
            painter.drawText(bg, Qt::AlignCenter, lbl);
        }

        // Chiral stereolabel (R/S)
        if (!at.stereoLabel().isEmpty()) {
            painter.save();
            QFont stereoFont("Helvetica", 9, QFont::Bold);
            stereoFont.setItalic(true);
            painter.setFont(stereoFont);
            painter.setPen(QColor(0x00, 0x50, 0xc8));
            painter.drawText(QPointF(p.x() + 9, p.y() - 7), at.stereoLabel());
            painter.restore();
        }
    }

    // 3. Draw Accompanying Graphics (Polymer brackets [ ... ]_n)
    for (const auto &g : m_item.accompanyingGraphics) {
        if (g.type() == GraphicObjectType::Bracket) {
            QRectF r = g.rect();
            painter.setPen(QPen(Qt::black, 1.8));
            painter.setBrush(Qt::NoBrush);
            double arm = 14.0;
            // Left bracket
            painter.drawLine(QPointF(r.left() + arm, r.top()), QPointF(r.left(), r.top()));
            painter.drawLine(QPointF(r.left(), r.top()), QPointF(r.left(), r.bottom()));
            painter.drawLine(QPointF(r.left(), r.bottom()), QPointF(r.left() + arm, r.bottom()));
            // Right bracket
            painter.drawLine(QPointF(r.right() - arm, r.top()), QPointF(r.right(), r.top()));
            painter.drawLine(QPointF(r.right(), r.top()), QPointF(r.right(), r.bottom()));
            painter.drawLine(QPointF(r.right(), r.bottom()), QPointF(r.right() - arm, r.bottom()));

            QFont subFont("Helvetica", 11, QFont::Bold);
            painter.setFont(subFont);
            painter.drawText(QPointF(r.right() + 4, r.bottom() + 4), g.bracketLabel());
        }
    }

    painter.restore();
}

// =============================================================================
// StructureLibraryDialog Implementation
// =============================================================================
StructureLibraryDialog::StructureLibraryDialog(ChemCanvas *canvas, QWidget *parent)
    : QDialog(parent), m_canvas(canvas) {
    setWindowTitle("Chemical Structure & Template Library — ChemDraw Master Catalog");
    resize(980, 560);
    setupUi();
    populateTemplates(StructureCategory::HeterocyclesAromatic, true);
}

void StructureLibraryDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    // 1. Category List (Left)
    auto *catPanel = new QWidget();
    auto *catLayout = new QVBoxLayout(catPanel);
    catLayout->setContentsMargins(0, 0, 4, 0);
    catLayout->setSpacing(4);
    catPanel->setFixedWidth(240);

    auto *catTitle = new QLabel("Categories");
    catTitle->setStyleSheet("font-weight: bold; color: #2c3e50; font-size: 12px;");
    catLayout->addWidget(catTitle);

    m_categoryList = new QListWidget();
    m_categoryList->addItems({
        "All Templates",
        "1. Heterocycles & Aromatics (Image 1)",
        "2. Stereochemical Standards (Image 2)",
        "3. Polymers & Repeat Units (Images 4 & 5)",
        "4. Organometallics & Coordination",
        "5. Bridged & Cage Ring Compounds",
        "6. Patent Markush Scaffolds (Image 4)",
        "7. Query & Generic Substructures"
    });
    m_categoryList->setCurrentRow(1); // Default to Image 1 Heterocycles
    connect(m_categoryList, &QListWidget::currentRowChanged, this, &StructureLibraryDialog::onCategoryChanged);
    catLayout->addWidget(m_categoryList, 1);
    splitter->addWidget(catPanel);

    // 2. Template Item List (Center)
    auto *tplPanel = new QWidget();
    auto *tplLayout = new QVBoxLayout(tplPanel);
    tplLayout->setContentsMargins(4, 0, 4, 0);
    tplLayout->setSpacing(4);
    tplPanel->setMinimumWidth(280);

    auto *tplTitle = new QLabel("Structures");
    tplTitle->setStyleSheet("font-weight: bold; color: #2c3e50; font-size: 12px;");
    tplLayout->addWidget(tplTitle);

    m_templateList = new QListWidget();
    connect(m_templateList, &QListWidget::currentRowChanged, this, &StructureLibraryDialog::onTemplateSelected);
    tplLayout->addWidget(m_templateList, 1);
    splitter->addWidget(tplPanel);

    // 3. Detail & Preview (Right)
    auto *rightPanel = new QWidget();
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(6, 0, 0, 0);
    rightLayout->setSpacing(6);
    rightPanel->setMinimumWidth(360);

    auto *prevTitle = new QLabel("2D Chemical Structure Preview");
    prevTitle->setStyleSheet("font-weight: bold; color: #2c3e50; font-size: 12px;");
    rightLayout->addWidget(prevTitle);

    m_previewWidget = new TemplatePreviewWidget();
    rightLayout->addWidget(m_previewWidget, 1);

    // Chemical metadata
    auto *infoBox = new QWidget();
    auto *infoLayout = new QGridLayout(infoBox);
    infoLayout->setContentsMargins(0, 4, 0, 4);
    infoLayout->setSpacing(4);

    m_nameLabel = new QLabel("-");
    m_nameLabel->setStyleSheet("font-weight: bold; font-size: 13px; color: #1a5276;");
    m_categoryLabel = new QLabel("-");
    m_formulaLabel = new QLabel("-");
    m_formulaLabel->setStyleSheet("font-family: monospace; font-weight: bold;");
    m_smilesLabel = new QLabel("-");
    m_smilesLabel->setStyleSheet("font-family: monospace; font-size: 11px;");
    m_smilesLabel->setWordWrap(true);
    m_descLabel = new QLabel("-");
    m_descLabel->setWordWrap(true);
    m_descLabel->setStyleSheet("color: #555;");

    infoLayout->addWidget(new QLabel("Name:"), 0, 0);
    infoLayout->addWidget(m_nameLabel, 0, 1);
    infoLayout->addWidget(new QLabel("Category:"), 1, 0);
    infoLayout->addWidget(m_categoryLabel, 1, 1);
    infoLayout->addWidget(new QLabel("Formula:"), 2, 0);
    infoLayout->addWidget(m_formulaLabel, 2, 1);
    infoLayout->addWidget(new QLabel("SMILES:"), 3, 0);
    infoLayout->addWidget(m_smilesLabel, 3, 1);
    infoLayout->addWidget(new QLabel("Description:"), 4, 0, Qt::AlignTop);
    infoLayout->addWidget(m_descLabel, 4, 1);

    rightLayout->addWidget(infoBox);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(2, 2);
    mainLayout->addWidget(splitter, 1);

    // Bottom Action Buttons
    auto *bottomBar = new QHBoxLayout();
    auto *btnInsert = new QPushButton("Insert into Active Canvas");
    btnInsert->setStyleSheet("background-color: #27ae60; color: white; font-weight: bold; padding: 6px 14px;");
    connect(btnInsert, &QPushButton::clicked, this, &StructureLibraryDialog::onInsertClicked);

    auto *btnCopySmiles = new QPushButton("Copy SMILES");
    connect(btnCopySmiles, &QPushButton::clicked, this, &StructureLibraryDialog::onCopySmilesClicked);

    auto *btnClose = new QPushButton("Close");
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);

    bottomBar->addWidget(btnInsert);
    bottomBar->addWidget(btnCopySmiles);
    bottomBar->addStretch();
    bottomBar->addWidget(btnClose);
    mainLayout->addLayout(bottomBar);
}

void StructureLibraryDialog::populateTemplates(StructureCategory cat, bool all) {
    m_templateList->clear();
    auto &lib = StructureLibrary::instance();
    m_currentItems = all ? lib.getAllTemplates() : lib.getTemplatesByCategory(cat);

    for (const auto &item : m_currentItems) {
        m_templateList->addItem(item.name);
    }

    if (!m_currentItems.isEmpty()) {
        m_templateList->setCurrentRow(0);
    }
}

void StructureLibraryDialog::onCategoryChanged(int row) {
    if (row == 0) {
        populateTemplates(StructureCategory::HeterocyclesAromatic, true);
    } else {
        StructureCategory cat = static_cast<StructureCategory>(row - 1);
        populateTemplates(cat, false);
    }
}

void StructureLibraryDialog::onTemplateSelected(int row) {
    if (row < 0 || row >= m_currentItems.size()) return;
    const auto &item = m_currentItems[row];

    m_previewWidget->setItem(item);
    m_nameLabel->setText(item.name);
    m_categoryLabel->setText(item.categoryName);
    m_formulaLabel->setText(item.formula);
    m_smilesLabel->setText(item.smiles);
    m_descLabel->setText(item.description);
}

ChemicalTemplateItem StructureLibraryDialog::selectedTemplate() const {
    int row = m_templateList->currentRow();
    if (row >= 0 && row < m_currentItems.size()) {
        return m_currentItems[row];
    }
    return m_currentItems.isEmpty() ? ChemicalTemplateItem{} : m_currentItems.first();
}

void StructureLibraryDialog::onInsertClicked() {
    if (!m_canvas) return;
    auto item = selectedTemplate();
    if (item.molecule.atomCount() == 0) {
        QMessageBox::warning(this, "Empty Template", "No chemical structure selected.");
        return;
    }

    Molecule mol = item.molecule;
    QPointF targetPos(200.0, 200.0);
    QRectF b = mol.boundingRect();
    QPointF delta = targetPos - b.center();
    mol.translate(delta);

    m_canvas->document()->addMolecule(mol);

    // Also add accompanying graphics (e.g. crossing polymer brackets)
    for (auto g : item.accompanyingGraphics) {
        g.translate(delta);
        m_canvas->document()->addGraphicObject(g);
    }

    m_canvas->rebuildScene();
    accept();
}

void StructureLibraryDialog::onCopySmilesClicked() {
    auto item = selectedTemplate();
    if (!item.smiles.isEmpty()) {
        QGuiApplication::clipboard()->setText(item.smiles);
    }
}

} // namespace MolForge
