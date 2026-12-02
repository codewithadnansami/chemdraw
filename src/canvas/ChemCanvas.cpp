#include "ChemCanvas.h"
#include "commands/UndoCommands.h"
#include "model/ChemicalAbbreviation.h"
#include "chemistry/PeriodicTable.h"
#include "chemistry/ChemistryEngine.h"
#include "chemistry/IupacNaming.h"
#include "dialogs/BondPropertiesDialog.h"
#include "dialogs/StructureCheckerDialog.h"
#include "orbitals/OrbitalEngine.h"
#include "biopolymers/BiopolymerEngine.h"
#include "chemistry/StereoEngine.h"
#include "structures/StructureLibrary.h"
#include "io/MolFileWriter.h"
#include "ui/ThemeManager.h"
#include <QLineEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QComboBox>
#include <QSpinBox>
#include <QTextEdit>
#include <QTextDocument>
#include <QAbstractTextDocumentLayout>
#include <QTextCursor>
#include <QTextCharFormat>
#include <QTextBlockFormat>
#include <QRegularExpression>
#include <QColorDialog>
#include <QInputDialog>
#include <QMenu>
#include <QContextMenuEvent>
#include <QMessageBox>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>
#include <QClipboard>
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QScrollBar>
#include <QFile>
#include <iostream>
#include <QFileInfo>
#include <QUrl>
#include <QMimeData>
#include <QShowEvent>
#include <QTimer>
#include <QLineF>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <cmath>
#include <algorithm>

namespace MolForge {

namespace {

void setTextDocumentFromObject(QTextDocument &document, const GraphicObject &object) {
    document.setDefaultFont(QFont(object.fontFamily(), object.fontSize(),
                                   object.isBold() ? QFont::Bold : QFont::Normal));
    if (!object.richText().isEmpty()) document.setHtml(object.richText());
    else document.setPlainText(object.text());
}

void applyTextFormatToDocument(QTextDocument &document, const QTextCharFormat &format) {
    QTextCursor cursor(&document);
    cursor.select(QTextCursor::Document);
    cursor.mergeCharFormat(format);
}

void pushGraphicChanges(QUndoStack &undoStack, Document &document,
                        const QList<GraphicObject> &changes, const QString &label) {
    if (changes.isEmpty()) return;
    undoStack.beginMacro(label);
    for (const GraphicObject &object : changes) {
        undoStack.push(new ChangeGraphicObjectCommand(&document, object));
    }
    undoStack.endMacro();
}

}

ChemCanvas::ChemCanvas(QWidget *parent)
    : QGraphicsView(parent), m_chemScene(new QGraphicsScene(this)) {
    setScene(m_chemScene);
    m_chemScene->setSceneRect(-500, -500, 4000, 4000);

    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::TextAntialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setMouseTracking(true);
    viewport()->setMouseTracking(true);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setDragMode(QGraphicsView::NoDrag);
    setAcceptDrops(true);
    viewport()->setAcceptDrops(true);
    viewport()->installEventFilter(this);
    setBackgroundBrush(ThemeManager::instance().color(ColorToken::CanvasWorkspace));

    centerOn(450, 450);

    connect(&m_undoStack, &QUndoStack::cleanChanged, this, [this](bool clean) {
        m_document.setModified(!clean);
        emit documentModified();
        viewport()->update();
    });

    connect(&m_undoStack, &QUndoStack::indexChanged, this, [this](int) {
        rebuildScene();
        emit documentModified();
        viewport()->update();
    });
}

static bool isBondTool(CanvasTool tool) {
    switch (tool) {
        case CanvasTool::BondSingle:
        case CanvasTool::BondDouble:
        case CanvasTool::BondDoubleCentered:
        case CanvasTool::BondDoubleRing:
        case CanvasTool::BondTriple:
        case CanvasTool::BondQuadruple:
        case CanvasTool::BondAromatic:
        case CanvasTool::BondDative:
        case CanvasTool::BondDoubleEither:
        case CanvasTool::BondAny:
        case CanvasTool::BondSingleOrDouble:
        case CanvasTool::BondSingleOrAromatic:
        case CanvasTool::BondDoubleOrAromatic:
        case CanvasTool::BondWedge:
        case CanvasTool::BondHashedWedge:
        case CanvasTool::BondDashed:
        case CanvasTool::BondHashed:
        case CanvasTool::BondWavy:
        case CanvasTool::BondBold:
        case CanvasTool::BondHollowWedge:
        case CanvasTool::BondMultiple:
            return true;
        default:
            return false;
    }
}

static std::pair<BondOrder, BondStyle> bondParamsForTool(CanvasTool tool) {
    switch (tool) {
        case CanvasTool::BondSingle: return {BondOrder::Single, BondStyle::Plain};
        case CanvasTool::BondDouble: return {BondOrder::Double, BondStyle::Plain};
        case CanvasTool::BondDoubleCentered: return {BondOrder::Double, BondStyle::DoubleCentered};
        case CanvasTool::BondDoubleRing: return {BondOrder::Double, BondStyle::DoubleRing};
        case CanvasTool::BondTriple: return {BondOrder::Triple, BondStyle::Plain};
        case CanvasTool::BondQuadruple: return {BondOrder::Quadruple, BondStyle::Plain};
        case CanvasTool::BondAromatic: return {BondOrder::Aromatic, BondStyle::Plain};
        case CanvasTool::BondDative: return {BondOrder::Dative, BondStyle::DativeArrow};
        case CanvasTool::BondDoubleEither: return {BondOrder::Double, BondStyle::DoubleEither};
        case CanvasTool::BondAny: return {BondOrder::Any, BondStyle::Plain};
        case CanvasTool::BondSingleOrDouble: return {BondOrder::SingleOrDouble, BondStyle::Plain};
        case CanvasTool::BondSingleOrAromatic: return {BondOrder::SingleOrAromatic, BondStyle::Plain};
        case CanvasTool::BondDoubleOrAromatic: return {BondOrder::DoubleOrAromatic, BondStyle::Plain};
        case CanvasTool::BondWedge: return {BondOrder::Single, BondStyle::Wedge};
        case CanvasTool::BondHashedWedge: return {BondOrder::Single, BondStyle::HashedWedge};
        case CanvasTool::BondDashed: return {BondOrder::Single, BondStyle::Dashed};
        case CanvasTool::BondHashed: return {BondOrder::Single, BondStyle::Hashed};
        case CanvasTool::BondWavy: return {BondOrder::Single, BondStyle::Wavy};
        case CanvasTool::BondBold: return {BondOrder::Single, BondStyle::Bold};
        case CanvasTool::BondHollowWedge: return {BondOrder::Single, BondStyle::HollowWedge};
        case CanvasTool::BondMultiple: return {BondOrder::Double, BondStyle::Plain};
        default: return {BondOrder::Single, BondStyle::Plain};
    }
}

void ChemCanvas::setTool(CanvasTool tool) {
    if (isInlineLabelEditing() && tool != m_currentTool) {
        commitInlineLabelEditor();
    }

    const bool structureTool =
        tool == CanvasTool::Atom || isBondTool(tool) ||
        tool == CanvasTool::Ring3 || tool == CanvasTool::Ring4 ||
        tool == CanvasTool::Ring5 || tool == CanvasTool::Ring6 ||
        tool == CanvasTool::Ring7 || tool == CanvasTool::Ring8 ||
        tool == CanvasTool::RingBenzene || tool == CanvasTool::RingCyclopentadiene ||
        tool == CanvasTool::RingChair1 || tool == CanvasTool::RingChair2 ||
        tool == CanvasTool::AcyclicChain || tool == CanvasTool::TemplatesTool ||
        tool == CanvasTool::ChemicalSymbols || tool == CanvasTool::QueryTools;

    setWorkspaceMode(structureTool ? CanvasWorkspaceMode::Structure
                                   : CanvasWorkspaceMode::Draw);

    if (m_currentTool != CanvasTool::SelectMarquee && m_currentTool != CanvasTool::SelectLasso) {
        m_lastDrawingTool = m_currentTool;
    }
    if (tool == CanvasTool::SelectPolygonalLasso) {
        m_currentTool = CanvasTool::SelectLasso;
        m_isPolygonLassoActive = true;
        m_polygonLassoPoints.clear();
    } else {
        m_currentTool = tool;
        if (tool != CanvasTool::SelectLasso) {
            m_isPolygonLassoActive = false;
            m_polygonLassoPoints.clear();
        }
    }

    switch (m_currentTool) {
        case CanvasTool::SelectMarquee:
        case CanvasTool::SelectLasso:
        case CanvasTool::StructurePerspective:
            setCursor(Qt::ArrowCursor);
            break;
        case CanvasTool::TextAnnotation:
            setCursor(Qt::IBeamCursor);
            break;
        case CanvasTool::Eraser:
            setCursor(Qt::PointingHandCursor);
            break;
        default:
            setCursor(Qt::CrossCursor);
            break;
    }

    emit toolChanged(tool);
    viewport()->update();
}

void ChemCanvas::setWorkspaceMode(CanvasWorkspaceMode mode) {
    if (m_workspaceMode == mode) return;
    m_workspaceMode = mode;
    emit workspaceModeChanged(mode);
}

void ChemCanvas::setZoomLevel(double factor) {
    factor = std::clamp(factor, 0.1, 16.0);
    if (std::abs(factor - m_zoomLevel) < 1e-4) return;
    double scaleRel = factor / m_zoomLevel;
    m_zoomLevel = factor;
    scale(scaleRel, scaleRel);
    emit zoomChanged(m_zoomLevel);
    updateInlineEditorPosition();
}

void ChemCanvas::zoomIn() {
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setZoomLevel(m_zoomLevel * 1.25);
}

void ChemCanvas::zoomOut() {
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    setZoomLevel(m_zoomLevel / 1.25);
}

void ChemCanvas::zoomFit() {
    zoomFitDrawing();
}

void ChemCanvas::zoomFitPage() {
    QSizeF pSize = m_document.pageSetup().pageSize();
    QRectF pageRect(100, 100, pSize.width(), pSize.height());
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    fitInView(pageRect.adjusted(-30, -30, 30, 30), Qt::KeepAspectRatio);
    m_zoomLevel = transform().m11();
    emit zoomChanged(m_zoomLevel);
    updateInlineEditorPosition();
}

void ChemCanvas::zoomFitDrawing() {
    QRectF bounds = m_document.boundingRect();
    if (bounds.isEmpty()) {
        zoomFitPage();
        return;
    }
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    fitInView(bounds.adjusted(-60, -60, 60, 60), Qt::KeepAspectRatio);
    m_zoomLevel = transform().m11();
    emit zoomChanged(m_zoomLevel);
    updateInlineEditorPosition();
}

void ChemCanvas::ensureSceneEncompasses(const QRectF &rect) {
    if (!rect.isValid() || rect.isEmpty()) return;
    QRectF cur = m_chemScene->sceneRect();
    if (!cur.contains(rect)) {
        QRectF united = cur.united(rect.adjusted(-600, -600, 600, 600));
        m_chemScene->setSceneRect(united);
    }
}

void ChemCanvas::newDocument() {
    m_undoStack.clear();
    m_document.clear();
    m_selectedAtomIds.clear();
    m_selectedBondIds.clear();
    m_selectedGraphicIds.clear();
    m_transformStartAtomPos.clear();
    m_transformStartGraphics.clear();
    m_activeSmartGuides.clear();
    m_isDragging = false;
    m_isMarqueeSelecting = false;
    m_isPolygonLassoActive = false;
    m_polygonLassoPoints.clear();
    m_lassoPolygon.clear();
    m_activeHandle = SelectionHandle::None;
    resetTransform();
    m_zoomLevel = 1.0;
    viewport()->update();
    emit documentModified();
}

void ChemCanvas::setupInlineEditor() {
    if (!m_inlineLabelEditor) {
        m_inlineLabelEditor = new QLineEdit(viewport());
        m_inlineLabelEditor->hide();
        m_inlineLabelEditor->setAlignment(Qt::AlignCenter);
        m_inlineLabelEditor->installEventFilter(this);
        connect(m_inlineLabelEditor, &QLineEdit::returnPressed, this, &ChemCanvas::commitInlineLabelEditor);
    }
    if (!m_inlineGraphicTextEditor) {
        m_inlineGraphicTextEditor = new QTextEdit(viewport());
        m_inlineGraphicTextEditor->hide();
        m_inlineGraphicTextEditor->setTabChangesFocus(false);
        m_inlineGraphicTextEditor->document()->setDocumentMargin(0);
        m_inlineGraphicTextEditor->installEventFilter(this);
        connect(m_inlineGraphicTextEditor, &QTextEdit::textChanged, this, [this] {
            if (m_editingNewGraphic && m_inlineGraphicTextEditor->isVisible()) {
                updateInlineEditorPosition();
            }
        });
    }
}

void ChemCanvas::syncInlineGraphicTextStyle() {
    if (!m_inlineGraphicTextEditor || !m_inlineGraphicTextEditor->isVisible()) return;
    const GraphicObject *object = m_document.graphicObject(m_editingGraphicId);
    if (!object || object->type() != GraphicObjectType::Text) return;

    QFont font = m_inlineGraphicTextEditor->font();
    font.setFamily(object->fontFamily());
    font.setPointSize(object->fontSize());
    font.setBold(object->isBold());
    font.setItalic(object->isItalic());
    font.setUnderline(object->isUnderline());
    m_inlineGraphicTextEditor->setFont(font);
}

void ChemCanvas::openInlineLabelEditor(uint64_t atomId, const QString &initialText) {
    if (isInlineLabelEditing()) {
        commitInlineLabelEditor();
    }

    setupInlineEditor();
    m_inlineGraphicTextEditor->hide();

    Atom *at = m_document.findAtom(atomId);
    if (!at) return;

    m_editingAtomId = atomId;
    m_editingGraphicId = 0;
    m_editingNewGraphic = false;

    const ThemeManager &theme = ThemeManager::instance();
    const QString qss = QString(
        "QLineEdit { background-color: %1; color: #000000; border: 1.5px solid %2; "
        "border-radius: 4px; padding: 2px 5px; font-weight: bold; font-family: Helvetica, Arial; font-size: 11pt; }")
        .arg(theme.color(ColorToken::CanvasPage).name(),
             theme.color(ColorToken::AccentPrimary).name());
    m_inlineLabelEditor->setStyleSheet(qss);

    if (!initialText.isEmpty()) {
        m_inlineLabelEditor->setText(initialText);
        m_inlineLabelEditor->setCursorPosition(initialText.length());
    } else {
        QString cur = at->displayLabel();
        m_inlineLabelEditor->setText(cur);
        m_inlineLabelEditor->selectAll();
    }

    updateInlineEditorPosition();
    m_inlineLabelEditor->show();
    m_inlineLabelEditor->setFocus();
    viewport()->update();
}

void ChemCanvas::openInlineGraphicTextEditor(uint64_t graphicId) {
    if (isInlineLabelEditing()) {
        commitInlineLabelEditor();
    }

    setupInlineEditor();
    GraphicObject *object = m_document.graphicObject(graphicId);
    if (!object || object->type() != GraphicObjectType::Text) return;

    selectGraphic(graphicId);
    m_inlineLabelEditor->hide();
    m_editingAtomId = 0;
    m_editingGraphicId = graphicId;
    m_editingNewGraphic = false;
    const ThemeManager &theme = ThemeManager::instance();
    m_inlineGraphicTextEditor->setStyleSheet(QString(
        "QTextEdit { background-color: %1; color: %3; border: 1.5px solid %2; border-radius: 4px; padding: 4px 6px; }")
        .arg(theme.color(ColorToken::CanvasPage).name(),
             theme.color(ColorToken::AccentPrimary).name(),
             theme.color(ColorToken::TextPrimary).name()));
    QFont editorFont = m_inlineGraphicTextEditor->font();
    editorFont.setPointSize(object->fontSize() > 0 ? object->fontSize() : 12);
    editorFont.setFamily(object->fontFamily());
    editorFont.setBold(object->isBold());
    editorFont.setItalic(object->isItalic());
    editorFont.setUnderline(object->isUnderline());
    m_inlineGraphicTextEditor->setFont(editorFont);
    if (!object->richText().isEmpty()) m_inlineGraphicTextEditor->setHtml(object->richText());
    else m_inlineGraphicTextEditor->setPlainText(object->text());
    m_inlineGraphicTextEditor->setAlignment(static_cast<Qt::Alignment>(object->textAlignment()));
    QTextCursor allText(m_inlineGraphicTextEditor->document());
    allText.select(QTextCursor::Document);
    QTextBlockFormat alignment;
    alignment.setAlignment(static_cast<Qt::Alignment>(object->textAlignment()));
    allText.mergeBlockFormat(alignment);
    QTextCharFormat baseStyle;
    baseStyle.setForeground(object->color());
    allText.mergeCharFormat(baseStyle);
    m_inlineGraphicTextEditor->moveCursor(QTextCursor::End);
    updateInlineEditorPosition();
    m_inlineGraphicTextEditor->show();
    m_inlineGraphicTextEditor->setFocus();
    m_inlineGraphicTextEditor->selectAll();
}

void ChemCanvas::openInlineNewTextEditor(const QPointF &position) {
    if (isInlineLabelEditing()) commitInlineLabelEditor();
    setupInlineEditor();
    m_inlineLabelEditor->hide();
    m_editingAtomId = 0;
    m_editingGraphicId = 0;
    m_editingNewGraphic = true;
    m_newGraphicPosition = position;
    m_inlineGraphicTextEditor->setFont(QFont("Helvetica", 12));
    m_inlineGraphicTextEditor->setAlignment(Qt::AlignLeft);
    const ThemeManager &theme = ThemeManager::instance();
    m_inlineGraphicTextEditor->setStyleSheet(QString(
        "QTextEdit { background-color: %1; color: %3; border: 1.5px solid %2; border-radius: 4px; padding: 4px 6px; }")
        .arg(theme.color(ColorToken::CanvasPage).name(),
             theme.color(ColorToken::AccentPrimary).name(),
             theme.color(ColorToken::TextPrimary).name()));
    m_inlineGraphicTextEditor->clear();
    m_inlineGraphicTextEditor->setTextColor(theme.color(ColorToken::TextPrimary));
    m_inlineGraphicTextEditor->show();
    m_inlineGraphicTextEditor->setFocus();
    updateInlineEditorPosition();
}

void ChemCanvas::commitInlineLabelEditor() {
    if (!m_inlineLabelEditor || !isInlineLabelEditing()) return;

    const uint64_t atomId = m_editingAtomId;
    const uint64_t graphicId = m_editingGraphicId;
    const bool isNewGraphic = m_editingNewGraphic;
    const QPointF newGraphicPosition = m_newGraphicPosition;
    m_editingAtomId = 0;
    m_editingGraphicId = 0;
    m_editingNewGraphic = false;
    const QString newText = atomId != 0
        ? m_inlineLabelEditor->text().trimmed()
        : m_inlineGraphicTextEditor->toPlainText().trimmed();
    const QString newRichText = atomId == 0 ? m_inlineGraphicTextEditor->document()->toHtml() : QString();
    m_inlineLabelEditor->hide();
    m_inlineGraphicTextEditor->hide();

    if (atomId != 0) {
        Atom *at = m_document.findAtom(atomId);
        if (at) {
        QString oldText = at->displayLabel();
        if (newText != oldText && !newText.isEmpty()) {
            m_undoStack.push(new ChangeAtomLabelCommand(&m_document, atomId, newText));
            emit documentModified();
            rebuildScene();
        }
        }
    } else if (isNewGraphic) {
        if (!newText.isEmpty()) {
            GraphicObject object(0, GraphicObjectType::Text);
            object.setPosition(newGraphicPosition);
            object.setText(newText);
            object.setRichText(newRichText);
            object.setTextAlignment(static_cast<int>(m_inlineGraphicTextEditor->alignment()));
            m_undoStack.push(new AddGraphicObjectCommand(&m_document, object));
            emit documentModified();
            rebuildScene();
        }
    } else if (GraphicObject *object = m_document.graphicObject(graphicId)) {
        if (newText != object->text() || newRichText != object->richText() ||
            static_cast<int>(m_inlineGraphicTextEditor->alignment()) != object->textAlignment()) {
            GraphicObject updated = *object;
            updated.setText(newText);
            updated.setRichText(newRichText);
            updated.setTextAlignment(static_cast<int>(m_inlineGraphicTextEditor->alignment()));
            m_undoStack.push(new ChangeGraphicObjectCommand(&m_document, updated));
        }
        emit documentModified();
        rebuildScene();
    }
    viewport()->update();
}

void ChemCanvas::cancelInlineLabelEditor() {
    if (!m_inlineLabelEditor || !isInlineLabelEditing()) return;
    m_editingAtomId = 0;
    m_editingGraphicId = 0;
    m_editingNewGraphic = false;
    m_inlineLabelEditor->hide();
    m_inlineGraphicTextEditor->hide();
    viewport()->update();
}

void ChemCanvas::updateInlineEditorPosition() {
    if (!isInlineLabelEditing()) return;

    QPointF scenePos;
    if (m_editingAtomId != 0) {
        Atom *at = m_document.findAtom(m_editingAtomId);
        if (!at) {
            m_inlineLabelEditor->hide();
            m_editingAtomId = 0;
            return;
        }
        scenePos = at->position();
    } else {
        if (m_editingNewGraphic) {
            scenePos = m_newGraphicPosition;
        } else {
            const GraphicObject *object = m_document.graphicObject(m_editingGraphicId);
            if (!object) {
                m_inlineLabelEditor->hide();
                m_editingGraphicId = 0;
                return;
            }
            scenePos = object->position();
        }
    }

    const QPoint vpPos = mapFromScene(scenePos);
    if (m_editingAtomId != 0) {
        if (!m_inlineLabelEditor || !m_inlineLabelEditor->isVisible()) return;
        QFontMetrics fm(m_inlineLabelEditor->font());
        const int textW = fm.horizontalAdvance(m_inlineLabelEditor->text());
        const int w = std::max(56, textW + 28);
        const int h = std::max(24, fm.height() + 8);
        m_inlineLabelEditor->setGeometry(vpPos.x() - w / 2, vpPos.y() - h / 2, w, h);
    } else {
        if (!m_inlineGraphicTextEditor || !m_inlineGraphicTextEditor->isVisible()) return;
        const int availableWidth = std::max(60, viewport()->width() - vpPos.x());
        const int availableHeight = std::max(36, viewport()->height() - vpPos.y());
        int w = std::min(availableWidth, std::max(110, static_cast<int>(220 * m_zoomLevel)));
        int h = std::min(availableHeight, std::max(36, static_cast<int>(90 * m_zoomLevel)));
        if (m_editingNewGraphic) {
            const QFontMetrics metrics(m_inlineGraphicTextEditor->font());
            int longestLineWidth = 0;
            const QStringList lines = m_inlineGraphicTextEditor->toPlainText().split('\n');
            for (const QString &line : lines) {
                longestLineWidth = std::max(longestLineWidth, metrics.horizontalAdvance(line));
            }
            w = std::min(availableWidth, std::max(110, longestLineWidth + 24));
            m_inlineGraphicTextEditor->document()->setTextWidth(std::max(40, w - 16));
            const int contentHeight = qCeil(
                m_inlineGraphicTextEditor->document()->documentLayout()->documentSize().height());
            h = std::min(availableHeight, std::max(metrics.lineSpacing() + 16, contentHeight + 16));
        }
        m_inlineGraphicTextEditor->setGeometry(vpPos.x(), vpPos.y(), w, h);
    }
}

bool ChemCanvas::eventFilter(QObject *watched, QEvent *event) {
    if (watched == viewport()) {
        if (event->type() == QEvent::DragEnter) {
            dragEnterEvent(static_cast<QDragEnterEvent *>(event));
            return event->isAccepted();
        } else if (event->type() == QEvent::DragMove) {
            dragMoveEvent(static_cast<QDragMoveEvent *>(event));
            return event->isAccepted();
        } else if (event->type() == QEvent::Drop) {
            dropEvent(static_cast<QDropEvent *>(event));
            return event->isAccepted();
        }
    }
    if (watched == m_inlineLabelEditor || watched == m_inlineGraphicTextEditor) {
        if (event->type() == QEvent::KeyPress) {
            QKeyEvent *ke = static_cast<QKeyEvent*>(event);
            if (watched == m_inlineGraphicTextEditor &&
                (ke->modifiers() & Qt::ControlModifier) &&
                (ke->key() == Qt::Key_B || ke->key() == Qt::Key_I || ke->key() == Qt::Key_U)) {
                const GraphicObject *object = m_document.graphicObject(m_editingGraphicId);
                if (object && object->type() == GraphicObjectType::Text) {
                    if (ke->key() == Qt::Key_B) setSelectedTextBold(!object->isBold());
                    else if (ke->key() == Qt::Key_I) setSelectedTextItalic(!object->isItalic());
                    else setSelectedTextUnderline(!object->isUnderline());
                }
                return true;
            }
            if (watched == m_inlineGraphicTextEditor &&
                ((ke->modifiers() & Qt::ControlModifier && ke->key() == Qt::Key_T) ||
                 (ke->modifiers() & Qt::ControlModifier && ke->modifiers() & Qt::ShiftModifier &&
                  (ke->key() == Qt::Key_L || ke->key() == Qt::Key_C ||
                   ke->key() == Qt::Key_R || ke->key() == Qt::Key_J)))) {
                if (ke->key() == Qt::Key_T) setSelectedTextPlain();
                else if (ke->key() == Qt::Key_L) setSelectedTextAlignment(Qt::AlignLeft);
                else if (ke->key() == Qt::Key_C) setSelectedTextAlignment(Qt::AlignHCenter);
                else if (ke->key() == Qt::Key_R) setSelectedTextAlignment(Qt::AlignRight);
                else setSelectedTextAlignment(Qt::AlignJustify);
                return true;
            }
            if (watched == m_inlineGraphicTextEditor &&
                ((ke->modifiers() & Qt::ControlModifier && ke->key() == Qt::Key_F) ||
                 ke->key() == Qt::Key_F9 || ke->key() == Qt::Key_F10)) {
                if (ke->key() == Qt::Key_F9) setSelectedTextScript(false);
                else if (ke->key() == Qt::Key_F10) setSelectedTextScript(true);
                else setSelectedTextFormulaSubscript();
                return true;
            }
            if (ke->key() == Qt::Key_Escape) {
                cancelInlineLabelEditor();
                return true;
            } else if (watched == m_inlineLabelEditor &&
                       (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter)) {
                commitInlineLabelEditor();
                return true;
            } else if (watched == m_inlineGraphicTextEditor &&
                       (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) &&
                       (ke->modifiers() & Qt::ControlModifier)) {
                commitInlineLabelEditor();
                return true;
            }
        } else if (event->type() == QEvent::FocusOut) {
            commitInlineLabelEditor();
            return false;
        }
    }
    return QGraphicsView::eventFilter(watched, event);
}

void ChemCanvas::scrollContentsBy(int dx, int dy) {
    QGraphicsView::scrollContentsBy(dx, dy);
    updateInlineEditorPosition();
}

void ChemCanvas::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);
    updateInlineEditorPosition();
}

void ChemCanvas::showEvent(QShowEvent *event) {
    QGraphicsView::showEvent(event);
    if (m_initialPageFitDone) return;

    QTimer::singleShot(0, this, [this] {
        if (m_initialPageFitDone || !isVisible() || viewport()->size().isEmpty()) return;
        m_initialPageFitDone = true;
        zoomFitPage();
    });
}

bool ChemCanvas::expandAbbreviation(uint64_t atomId) {
    Atom *at = m_document.findAtom(atomId);
    if (!at) return false;

    if (!ChemicalAbbreviationManager::instance().canExpand(at->displayLabel())) {
        return false;
    }

    m_undoStack.push(new ExpandAbbreviationCommand(&m_document, atomId));
    emit documentModified();
    rebuildScene();
    viewport()->update();
    return true;
}

void ChemCanvas::expandSelectedAbbreviations() {
    for (uint64_t aId : m_selectedAtomIds) {
        expandAbbreviation(aId);
    }
}

bool ChemCanvas::loadFromFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isObject()) return false;

    m_undoStack.clear();
    m_document = Document::fromJson(doc.object());
    m_selectedAtomIds.clear();
    m_selectedBondIds.clear();
    m_selectedGraphicIds.clear();
    viewport()->update();
    emit documentModified();
    return true;
}

bool ChemCanvas::saveToFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QJsonDocument doc(m_document.toJson());
    file.write(doc.toJson());
    m_document.setModified(false);
    m_undoStack.setClean();
    return true;
}

void ChemCanvas::selectAll() {
    m_selectedAtomIds.clear();
    m_selectedBondIds.clear();
    m_selectedGraphicIds.clear();

    for (const auto &mol : m_document.molecules()) {
        if (!mol.isVisible()) continue;
        for (const auto &at : mol.atoms()) m_selectedAtomIds.append(at.id());
        for (const auto &b : mol.bonds()) m_selectedBondIds.append(b.id());
    }
    for (const auto &g : m_document.graphicObjects()) {
        if (!g.isVisible()) continue;
        m_selectedGraphicIds.append(g.id());
    }
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    viewport()->update();
}

void ChemCanvas::clearSelection() {
    m_selectedAtomIds.clear();
    m_selectedBondIds.clear();
    m_selectedGraphicIds.clear();
    m_activeHandle = SelectionHandle::None;
    m_isPolygonLassoActive = false;
    m_polygonLassoPoints.clear();
    m_hasCustomPivot = false;
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    emit selectionBoundsChanged(QRectF());
    viewport()->update();
}

void ChemCanvas::invertSelection() {
    QList<uint64_t> newSelectedAtoms;
    QList<uint64_t> newSelectedBonds;
    for (const auto &mol : m_document.molecules()) {
        if (!mol.isVisible()) continue;
        for (const auto &at : mol.atoms()) {
            if (!m_selectedAtomIds.contains(at.id())) {
                newSelectedAtoms.append(at.id());
            }
        }
        for (const auto &b : mol.bonds()) {
            if (!m_selectedBondIds.contains(b.id())) {
                newSelectedBonds.append(b.id());
            }
        }
    }
    m_selectedAtomIds = newSelectedAtoms;
    m_selectedBondIds = newSelectedBonds;
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    emit selectionBoundsChanged(selectionBoundingRect());
    viewport()->update();
}

void ChemCanvas::selectMoleculeAt(uint64_t atomOrBondId) {
    uint64_t molId = 0;
    bool found = m_document.findAtom(atomOrBondId, &molId);
    if (!found) found = m_document.findBond(atomOrBondId, &molId);
    if (found) {
        Molecule *mol = m_document.molecule(molId);
        if (mol && mol->isVisible()) {
            m_selectedAtomIds.clear();
            m_selectedBondIds.clear();
            m_selectedGraphicIds.clear();
            for (const auto &at : mol->atoms()) m_selectedAtomIds.append(at.id());
            for (const auto &b : mol->bonds()) m_selectedBondIds.append(b.id());
            emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
            emit selectionBoundsChanged(selectionBoundingRect());
            viewport()->update();
        }
    }
}

void ChemCanvas::selectAtom(uint64_t atomId, bool toggle) {
    if (!toggle) {
        m_selectedAtomIds.clear();
        m_selectedBondIds.clear();
        m_selectedGraphicIds.clear();
        m_selectedAtomIds.append(atomId);
    } else {
        if (m_selectedAtomIds.contains(atomId)) m_selectedAtomIds.removeAll(atomId);
        else m_selectedAtomIds.append(atomId);
    }
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    emit selectionBoundsChanged(selectionBoundingRect());
    viewport()->update();
}

void ChemCanvas::selectBond(uint64_t bondId, bool toggle) {
    if (!toggle) {
        m_selectedAtomIds.clear();
        m_selectedBondIds.clear();
        m_selectedGraphicIds.clear();
        m_selectedBondIds.append(bondId);
    } else {
        if (m_selectedBondIds.contains(bondId)) m_selectedBondIds.removeAll(bondId);
        else m_selectedBondIds.append(bondId);
    }
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    emit selectionBoundsChanged(selectionBoundingRect());
    viewport()->update();
}

void ChemCanvas::selectGraphic(uint64_t graphicId, bool toggle) {
    const GraphicObject *graphic = m_document.graphicObject(graphicId);
    if (!graphic || !graphic->isVisible()) return;
    if (!toggle) {
        m_selectedAtomIds.clear();
        m_selectedBondIds.clear();
        m_selectedGraphicIds.clear();
        m_selectedGraphicIds.append(graphicId);
    } else {
        if (m_selectedGraphicIds.contains(graphicId)) m_selectedGraphicIds.removeAll(graphicId);
        else m_selectedGraphicIds.append(graphicId);
    }
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    emit selectionBoundsChanged(selectionBoundingRect());
    viewport()->update();
}

bool ChemCanvas::setMoleculeVisible(uint64_t moleculeId, bool visible) {
    Molecule *mol = m_document.molecule(moleculeId);
    if (!mol || mol->isVisible() == visible) return false;
    if (!visible) {
        for (const auto &atom : mol->atoms()) m_selectedAtomIds.removeAll(atom.id());
        for (const auto &bond : mol->bonds()) m_selectedBondIds.removeAll(bond.id());
        emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
        emit selectionBoundsChanged(selectionBoundingRect());
    }
    m_undoStack.push(new SetMoleculeVisibilityCommand(&m_document, moleculeId, visible));
    return true;
}

bool ChemCanvas::setGraphicVisible(uint64_t graphicId, bool visible) {
    GraphicObject *graphic = m_document.graphicObject(graphicId);
    if (!graphic || graphic->isVisible() == visible) return false;
    if (!visible) {
        m_selectedGraphicIds.removeAll(graphicId);
        emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
        emit selectionBoundsChanged(selectionBoundingRect());
    }
    GraphicObject updated = *graphic;
    updated.setVisible(visible);
    m_undoStack.push(new ChangeGraphicObjectCommand(&m_document, updated));
    return true;
}

void ChemCanvas::selectObjectsInPolygon(const QPolygonF &poly, bool addToSelection) {
    if (!addToSelection) {
        m_selectedAtomIds.clear();
        m_selectedBondIds.clear();
        m_selectedGraphicIds.clear();
    }
    for (const auto &mol : m_document.molecules()) {
        if (!mol.isVisible()) continue;
        for (const auto &at : mol.atoms()) {
            if (poly.containsPoint(at.position(), Qt::OddEvenFill)) {
                if (!m_selectedAtomIds.contains(at.id())) m_selectedAtomIds.append(at.id());
            }
        }
        for (const auto &b : mol.bonds()) {
            const Atom *a1 = mol.atom(b.atom1Id());
            const Atom *a2 = mol.atom(b.atom2Id());
            if (a1 && a2 && poly.containsPoint(a1->position(), Qt::OddEvenFill) &&
                poly.containsPoint(a2->position(), Qt::OddEvenFill)) {
                if (!m_selectedBondIds.contains(b.id())) m_selectedBondIds.append(b.id());
            }
        }
    }
    for (const auto &g : m_document.graphicObjects()) {
        if (!g.isVisible()) continue;
        if (poly.containsPoint(g.position(), Qt::OddEvenFill) ||
            poly.containsPoint(g.boundingRect().center(), Qt::OddEvenFill)) {
            if (!m_selectedGraphicIds.contains(g.id())) m_selectedGraphicIds.append(g.id());
        }
    }
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    emit selectionBoundsChanged(selectionBoundingRect());
    viewport()->update();
}

Molecule ChemCanvas::selectedFragment() const {
    QSet<uint64_t> selectedIds(m_selectedAtomIds.cbegin(), m_selectedAtomIds.cend());
    for (const Molecule &molecule : m_document.molecules()) {
        for (uint64_t bondId : m_selectedBondIds) {
            const Bond *bond = molecule.bond(bondId);
            if (!bond) continue;
            selectedIds.insert(bond->atom1Id());
            selectedIds.insert(bond->atom2Id());
        }
    }

    Molecule fragment(0, "Selected fragment");
    QMap<uint64_t, uint64_t> atomIdMap;
    for (const Molecule &molecule : m_document.molecules()) {
        for (const Atom &atom : molecule.atoms()) {
            if (!selectedIds.contains(atom.id())) continue;
            Atom copy = atom;
            const uint64_t newId = fragment.addAtom(copy);
            atomIdMap.insert(atom.id(), newId);
        }
        for (const Bond &bond : molecule.bonds()) {
            if (!selectedIds.contains(bond.atom1Id()) || !selectedIds.contains(bond.atom2Id()))
                continue;
            Bond copy = bond;
            copy.setId(0);
            copy.setAtom1Id(atomIdMap.value(bond.atom1Id()));
            copy.setAtom2Id(atomIdMap.value(bond.atom2Id()));
            fragment.addBond(copy);
        }
    }
    return fragment;
}

void ChemCanvas::changeSelectedAtomsElement(const QString &elem) {
    if (m_selectedAtomIds.isEmpty()) return;
    m_undoStack.beginMacro(QString("Change Elements to %1").arg(elem));
    for (uint64_t aId : m_selectedAtomIds) {
        m_undoStack.push(new ChangeAtomElementCommand(&m_document, aId, elem));
    }
    m_undoStack.endMacro();
    emit documentModified();
    rebuildScene();
    viewport()->update();
}

double ChemCanvas::calculateSproutAngle(uint64_t atomId) const {
    uint64_t molId = 0;
    const Atom *at = m_document.findAtom(atomId, &molId);
    const Molecule *mol = m_document.molecule(molId);
    if (!at || !mol) return 0.0;

    auto bonds = mol->connectedBonds(at->id());
    if (bonds.isEmpty()) return 0.0;
    if (bonds.size() == 1) {
        const Bond *b = mol->bond(bonds.first());
        if (b) {
            uint64_t otherId = (b->atom1Id() == at->id()) ? b->atom2Id() : b->atom1Id();
            const Atom *otherAt = mol->atom(otherId);
            if (otherAt) {
                QPointF diff = at->position() - otherAt->position();
                double baseAngle = std::atan2(diff.y(), diff.x());
                return baseAngle + (at->position().y() < otherAt->position().y() ? -M_PI / 3.0 : M_PI / 3.0);
            }
        }
    }
    QList<double> angles;
    for (uint64_t bId : bonds) {
        const Bond *b = mol->bond(bId);
        if (b) {
            uint64_t otherId = (b->atom1Id() == at->id()) ? b->atom2Id() : b->atom1Id();
            const Atom *otherAt = mol->atom(otherId);
            if (otherAt) {
                QPointF d = otherAt->position() - at->position();
                angles.append(std::atan2(d.y(), d.x()));
            }
        }
    }
    std::sort(angles.begin(), angles.end());
    double maxGap = 0;
    double bisector = 0;
    for (int i = 0; i < angles.size(); ++i) {
        double a1 = angles[i];
        double a2 = (i + 1 < angles.size()) ? angles[i + 1] : (angles[0] + 2.0 * M_PI);
        double gap = a2 - a1;
        if (gap > maxGap) {
            maxGap = gap;
            bisector = a1 + gap / 2.0;
        }
    }
    return bisector;
}

void ChemCanvas::setShowChemicalWarnings(bool show) {
    m_showChemicalWarnings = show;
    viewport()->update();
}

void ChemCanvas::setShowIupacAtomNumbers(bool show) {
    m_showIupacAtomNumbers = show;
    viewport()->update();
}

void ChemCanvas::setShowRulers(bool show) {
    if (m_showRulers != show) {
        m_showRulers = show;
        viewport()->update();
    }
}

void ChemCanvas::setShowCrosshairs(bool show) {
    if (m_showCrosshairs != show) {
        m_showCrosshairs = show;
        viewport()->update();
    }
}

void ChemCanvas::paintSelectedColor(const QColor &color) {
    bool mod = false;
    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) { at->setColor(color); mod = true; }
    }
    for (uint64_t bId : m_selectedBondIds) {
        Bond *b = m_document.findBond(bId);
        if (b) { b->setColor(color); mod = true; }
    }
    QList<GraphicObject> graphicChanges;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->color() == color) continue;
        GraphicObject updated = *object;
        updated.setColor(color);
        if (updated.type() == GraphicObjectType::Text) {
            QTextDocument document;
            setTextDocumentFromObject(document, updated);
            QTextCharFormat format;
            format.setForeground(color);
            applyTextFormatToDocument(document, format);
            updated.setText(document.toPlainText());
            updated.setRichText(document.toHtml());
        }
        graphicChanges.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, graphicChanges, "Change Graphic Color");
    mod = mod || !graphicChanges.isEmpty();
    syncInlineGraphicTextStyle();
    if (mod) {
        emit documentModified();
        viewport()->update();
    }
}

void ChemCanvas::setSelectedBondThickness(double thickness) {
    bool mod = false;
    for (uint64_t bId : m_selectedBondIds) {
        Bond *b = m_document.findBond(bId);
        if (b) { b->setCustomThickness(thickness); mod = true; }
    }
    if (mod) {
        emit documentModified();
        viewport()->update();
    }
}

void ChemCanvas::setSelectedBondStyle(BondStyle style) {
    bool mod = false;
    for (uint64_t bId : m_selectedBondIds) {
        Bond *b = m_document.findBond(bId);
        if (b) { b->setStyle(style); mod = true; }
    }
    if (mod) {
        emit documentModified();
        viewport()->update();
    }
}

void ChemCanvas::setSelectedTextFontFamily(const QString &family) {
    if (family.trimmed().isEmpty()) return;
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCharFormat format;
        format.setFontFamily(family);
        m_inlineGraphicTextEditor->mergeCurrentCharFormat(format);
        return;
    }
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text || object->fontFamily() == family) continue;
        GraphicObject updated = *object;
        updated.setFontFamily(family);
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        QTextCharFormat format;
        format.setFontFamily(family);
        applyTextFormatToDocument(document, format);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Change Text Font");
    syncInlineGraphicTextStyle();
}

void ChemCanvas::setSelectedTextFontSize(int pointSize) {
    if (pointSize < 1 || pointSize > 512) return;
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCharFormat format;
        format.setFontPointSize(pointSize);
        m_inlineGraphicTextEditor->mergeCurrentCharFormat(format);
        return;
    }
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text || object->fontSize() == pointSize) continue;
        GraphicObject updated = *object;
        updated.setFontSize(pointSize);
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        QTextCharFormat format;
        format.setFontPointSize(pointSize);
        applyTextFormatToDocument(document, format);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Change Text Size");
    syncInlineGraphicTextStyle();
}

void ChemCanvas::setSelectedTextPlain() {
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCursor cursor = m_inlineGraphicTextEditor->textCursor();
        cursor.select(QTextCursor::Document);
        QTextCharFormat format;
        format.setFontFamily(m_inlineGraphicTextEditor->font().family());
        format.setFontPointSize(m_inlineGraphicTextEditor->font().pointSizeF());
        format.setFontWeight(QFont::Normal);
        format.setFontItalic(false);
        format.setFontUnderline(false);
        format.setVerticalAlignment(QTextCharFormat::AlignNormal);
        format.setForeground(m_inlineGraphicTextEditor->textColor());
        cursor.mergeCharFormat(format);
        m_inlineGraphicTextEditor->setTextCursor(cursor);
        m_inlineGraphicTextEditor->setCurrentCharFormat(format);
        return;
    }

    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text ||
            (object->richText().isEmpty() && !object->isBold() &&
             !object->isItalic() && !object->isUnderline())) continue;
        GraphicObject updated = *object;
        updated.setRichText(QString());
        updated.setBold(false);
        updated.setItalic(false);
        updated.setUnderline(false);
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Plain Text");
}

void ChemCanvas::setSelectedTextBold(bool bold) {
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCharFormat format;
        format.setFontWeight(bold ? QFont::Bold : QFont::Normal);
        m_inlineGraphicTextEditor->mergeCurrentCharFormat(format);
        return;
    }
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text || object->isBold() == bold) continue;
        GraphicObject updated = *object;
        updated.setBold(bold);
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        QTextCharFormat format;
        format.setFontWeight(bold ? QFont::Bold : QFont::Normal);
        applyTextFormatToDocument(document, format);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Toggle Bold Text");
    syncInlineGraphicTextStyle();
}

void ChemCanvas::setSelectedTextItalic(bool italic) {
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCharFormat format;
        format.setFontItalic(italic);
        m_inlineGraphicTextEditor->mergeCurrentCharFormat(format);
        return;
    }
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text || object->isItalic() == italic) continue;
        GraphicObject updated = *object;
        updated.setItalic(italic);
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        QTextCharFormat format;
        format.setFontItalic(italic);
        applyTextFormatToDocument(document, format);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Toggle Italic Text");
    syncInlineGraphicTextStyle();
}

void ChemCanvas::setSelectedTextUnderline(bool underline) {
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCharFormat format;
        format.setFontUnderline(underline);
        m_inlineGraphicTextEditor->mergeCurrentCharFormat(format);
        return;
    }
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text || object->isUnderline() == underline) continue;
        GraphicObject updated = *object;
        updated.setUnderline(underline);
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        QTextCharFormat format;
        format.setFontUnderline(underline);
        applyTextFormatToDocument(document, format);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Toggle Underline Text");
    syncInlineGraphicTextStyle();
}

void ChemCanvas::setSelectedTextAlignment(Qt::Alignment alignment) {
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextCursor cursor = m_inlineGraphicTextEditor->textCursor();
        cursor.select(QTextCursor::Document);
        QTextBlockFormat blockFormat;
        blockFormat.setAlignment(alignment);
        cursor.mergeBlockFormat(blockFormat);
        m_inlineGraphicTextEditor->setTextCursor(cursor);
    }

    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text ||
            object->textAlignment() == static_cast<int>(alignment)) continue;
        GraphicObject updated = *object;
        updated.setTextAlignment(static_cast<int>(alignment));
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        QTextCursor cursor(&document);
        cursor.select(QTextCursor::Document);
        QTextBlockFormat blockFormat;
        blockFormat.setAlignment(alignment);
        cursor.mergeBlockFormat(blockFormat);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Align Text");
}

void ChemCanvas::setSelectedTextScript(bool superscript) {
    QTextCharFormat format;
    format.setVerticalAlignment(superscript ? QTextCharFormat::AlignSuperScript
                                            : QTextCharFormat::AlignSubScript);
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        m_inlineGraphicTextEditor->mergeCurrentCharFormat(format);
        return;
    }

    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text) continue;
        GraphicObject updated = *object;
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        applyTextFormatToDocument(document, format);
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes,
                       superscript ? "Superscript Text" : "Subscript Text");
}

void ChemCanvas::setSelectedTextFormulaSubscript() {
    const QRegularExpression formulaDigits(QStringLiteral("(?<=[A-Za-z)])\\d+"));
    if (m_inlineGraphicTextEditor && m_inlineGraphicTextEditor->isVisible()) {
        QTextDocument *document = m_inlineGraphicTextEditor->document();
        const QString plainText = document->toPlainText();
        auto matches = formulaDigits.globalMatch(plainText);
        while (matches.hasNext()) {
            const QRegularExpressionMatch match = matches.next();
            QTextCursor cursor(document);
            cursor.setPosition(match.capturedStart());
            cursor.setPosition(match.capturedEnd(), QTextCursor::KeepAnchor);
            QTextCharFormat format;
            format.setVerticalAlignment(QTextCharFormat::AlignSubScript);
            cursor.mergeCharFormat(format);
        }
        return;
    }

    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Text) continue;
        GraphicObject updated = *object;
        QTextDocument document;
        setTextDocumentFromObject(document, updated);
        auto matches = formulaDigits.globalMatch(document.toPlainText());
        while (matches.hasNext()) {
            const QRegularExpressionMatch match = matches.next();
            QTextCursor cursor(&document);
            cursor.setPosition(match.capturedStart());
            cursor.setPosition(match.capturedEnd(), QTextCursor::KeepAnchor);
            QTextCharFormat format;
            format.setVerticalAlignment(QTextCharFormat::AlignSubScript);
            cursor.mergeCharFormat(format);
        }
        updated.setText(document.toPlainText());
        updated.setRichText(document.toHtml());
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Format Chemical Formula");
}

void ChemCanvas::setSelectedShapeFillColor(const QColor &color) {
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Shape || object->fillColor() == color) continue;
        GraphicObject updated = *object;
        updated.setFillColor(color);
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Change Shape Fill");
}

void ChemCanvas::setSelectedShapeStrokeWidth(double width) {
    if (!std::isfinite(width) || width < 0.1 || width > 100.0) return;
    QList<GraphicObject> changes;
    for (uint64_t id : m_selectedGraphicIds) {
        const GraphicObject *object = m_document.graphicObject(id);
        if (!object || object->type() != GraphicObjectType::Shape ||
            qFuzzyCompare(object->strokeWidth(), width)) continue;
        GraphicObject updated = *object;
        updated.setStrokeWidth(width);
        changes.append(updated);
    }
    pushGraphicChanges(m_undoStack, m_document, changes, "Change Shape Line Width");
}

void ChemCanvas::cleanUpStructure() {
    bool anyCleaned = false;
    QSet<uint64_t> molIdsToClean;
    if (!m_selectedAtomIds.isEmpty()) {
        for (uint64_t aId : m_selectedAtomIds) {
            for (const auto &m : m_document.molecules()) {
                if (m.hasAtom(aId)) molIdsToClean.insert(m.id());
            }
        }
    } else {
        for (const auto &m : m_document.molecules()) {
            molIdsToClean.insert(m.id());
        }
    }

    for (uint64_t mId : molIdsToClean) {
        Molecule *mol = m_document.molecule(mId);
        if (mol && mol->atomCount() > 1) {
            ChemistryEngine::instance().clean2D(*mol, m_standardBondLength);
            anyCleaned = true;
        }
    }

    if (anyCleaned) {
        rebuildScene();
        emit documentModified();
        viewport()->update();
    }
}

void ChemCanvas::highlightSelected(const QColor &color) {
    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) at->setHighlightColor(color);
    }
    for (uint64_t bId : m_selectedBondIds) {
        Bond *b = m_document.findBond(bId);
        if (b) b->setHighlightColor(color);
    }
    rebuildScene();
    viewport()->update();
    emit documentModified();
}

void ChemCanvas::clearHighlightSelected() {
    highlightSelected(Qt::transparent);
}

void ChemCanvas::setProblemHighlight(uint64_t bondId, uint64_t atomId) {
    m_problemBondId = bondId;
    m_problemAtomId = atomId;
    viewport()->update();
}

void ChemCanvas::openBondPropertiesDialog(uint64_t bondId) {
    Bond *b = m_document.findBond(bondId);
    if (!b) return;

    BondPropertiesDialog dlg(*b, this);
    if (dlg.exec() == QDialog::Accepted) {
        b->setOrder(dlg.selectedOrder());
        b->setStyle(dlg.selectedStyle());
        b->setTopology(dlg.selectedTopology());
        b->setReactingCenter(dlg.selectedReactingCenter());
        b->setCustomThickness(dlg.selectedThickness());
        b->setColor(dlg.selectedColor());
        b->setHighlightColor(dlg.selectedHighlightColor());

        rebuildScene();
        viewport()->update();
        emit documentModified();
    }
}

void ChemCanvas::checkStructureQuality() {
    if (m_document.molecules().isEmpty()) {
        QMessageBox::information(this, "Structure Checker", "No chemical molecules on canvas.");
        return;
    }
    Molecule &mol = m_document.molecules().first();
    StructureCheckerDialog dlg(&mol, m_standardBondLength, this);
    connect(&dlg, &StructureCheckerDialog::highlightIssueRequested, this, &ChemCanvas::setProblemHighlight);
    connect(&dlg, &StructureCheckerDialog::cleanStructureRequested, this, [this]{
        m_problemBondId = 0;
        m_problemAtomId = 0;
        rebuildScene();
        viewport()->update();
        emit documentModified();
    });
    dlg.exec();
    m_problemBondId = 0;
    m_problemAtomId = 0;
    viewport()->update();
}

void ChemCanvas::deleteSelection() {
    if (m_selectedAtomIds.isEmpty() && m_selectedBondIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;
    auto *cmd = new DeleteSelectionCommand(&m_document, m_selectedAtomIds, m_selectedBondIds, m_selectedGraphicIds);
    m_undoStack.push(cmd);
    m_selectedAtomIds.clear();
    m_selectedBondIds.clear();
    m_selectedGraphicIds.clear();
    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    viewport()->update();
}

void ChemCanvas::copySelection() {
    QJsonObject copyObj;
    QJsonArray atomArr, bondArr, grArr;

    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) atomArr.append(at->toJson());
    }
    for (uint64_t bId : m_selectedBondIds) {
        Bond *b = m_document.findBond(bId);
        if (b) bondArr.append(b->toJson());
    }
    for (uint64_t gId : m_selectedGraphicIds) {
        GraphicObject *g = m_document.graphicObject(gId);
        if (g) grArr.append(g->toJson());
    }

    copyObj["molforge_clipboard"] = true;
    copyObj["atoms"] = atomArr;
    copyObj["bonds"] = bondArr;
    copyObj["graphics"] = grArr;

    QClipboard *cb = QApplication::clipboard();
    cb->setText(QString::fromUtf8(QJsonDocument(copyObj).toJson()));
}

void ChemCanvas::cutSelection() {
    copySelection();
    deleteSelection();
}

void ChemCanvas::paste() {
    QClipboard *cb = QApplication::clipboard();
    QString text = cb->text();
    QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8());
    if (!doc.isObject() || !doc.object().contains("molforge_clipboard")) return;

    QJsonObject obj = doc.object();
    QJsonArray atomArr = obj["atoms"].toArray();
    QJsonArray bondArr = obj["bonds"].toArray();
    QJsonArray grArr = obj["graphics"].toArray();

    m_selectedAtomIds.clear();
    m_selectedBondIds.clear();
    m_selectedGraphicIds.clear();

    QMap<uint64_t, uint64_t> oldToNewAtomId;
    Molecule pastedMol(0, "Pasted");

    for (const auto &v : atomArr) {
        Atom at = Atom::fromJson(v.toObject());
        uint64_t oldId = at.id();
        at.setPosition(at.position() + QPointF(30, 30));
        uint64_t newId = pastedMol.addAtom(at);
        oldToNewAtomId[oldId] = newId;
        m_selectedAtomIds.append(newId);
    }

    for (const auto &v : bondArr) {
        Bond b = Bond::fromJson(v.toObject());
        if (oldToNewAtomId.contains(b.atom1Id()) && oldToNewAtomId.contains(b.atom2Id())) {
            b.setAtom1Id(oldToNewAtomId[b.atom1Id()]);
            b.setAtom2Id(oldToNewAtomId[b.atom2Id()]);
            uint64_t newBId = pastedMol.addBond(b);
            m_selectedBondIds.append(newBId);
        }
    }

    if (!pastedMol.isEmpty()) {
        auto *cmd = new AddMoleculeCommand(&m_document, pastedMol);
        m_undoStack.push(cmd);
        const Molecule *actualMol = m_document.molecule(cmd->moleculeId());
        if (actualMol) {
            m_selectedAtomIds.clear();
            m_selectedBondIds.clear();
            for (const auto &at : actualMol->atoms()) m_selectedAtomIds.append(at.id());
            for (const auto &b : actualMol->bonds()) m_selectedBondIds.append(b.id());
        }
    }

    for (const auto &v : grArr) {
        GraphicObject g = GraphicObject::fromJson(v.toObject());
        g.translate(QPointF(30, 30));
        auto *gCmd = new AddGraphicObjectCommand(&m_document, g);
        m_undoStack.push(gCmd);
        m_selectedGraphicIds.append(gCmd->objectId());
    }

    emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
    viewport()->update();
}

void ChemCanvas::duplicateSelection() {
    if (m_selectedAtomIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;

    QPointF offset(20.0, 20.0);
    QList<Molecule> newMolecules;
    QList<GraphicObject> newGraphics;

    QMap<uint64_t, QList<uint64_t>> molAtomsMap;
    for (uint64_t aId : m_selectedAtomIds) {
        uint64_t mId = 0;
        if (m_document.findAtom(aId, &mId)) {
            molAtomsMap[mId].append(aId);
        }
    }

    QList<uint64_t> newlySelectedAtomIds;
    QList<uint64_t> newlySelectedBondIds;
    QList<uint64_t> newlySelectedGraphicIds;

    for (auto it = molAtomsMap.begin(); it != molAtomsMap.end(); ++it) {
        Molecule *origMol = m_document.molecule(it.key());
        if (!origMol) continue;

        Molecule clonedMol(0, origMol->name() + "_copy");
        QMap<uint64_t, uint64_t> oldToNewAtomId;
        for (uint64_t aId : it.value()) {
            const Atom *at = origMol->atom(aId);
            if (at) {
                Atom clonedAt = *at;
                clonedAt.setId(0);
                clonedAt.setPosition(clonedAt.position() + offset);
                uint64_t newAId = clonedMol.addAtom(clonedAt);
                oldToNewAtomId[aId] = newAId;
            }
        }

        for (const auto &b : origMol->bonds()) {
            if (oldToNewAtomId.contains(b.atom1Id()) && oldToNewAtomId.contains(b.atom2Id())) {
                Bond clonedB = b;
                clonedB.setId(0);
                clonedB.setAtom1Id(oldToNewAtomId[b.atom1Id()]);
                clonedB.setAtom2Id(oldToNewAtomId[b.atom2Id()]);
                clonedMol.addBond(clonedB);
            }
        }

        if (!clonedMol.isEmpty()) {
            newMolecules.append(clonedMol);
        }
    }

    for (uint64_t gId : m_selectedGraphicIds) {
        GraphicObject *g = m_document.graphicObject(gId);
        if (g) {
            GraphicObject clonedG = *g;
            clonedG.setId(0);
            clonedG.setPosition(clonedG.position() + offset);
            if (clonedG.type() == GraphicObjectType::PenCurve) {
                QPolygonF pts = clonedG.penPoints();
                for (int i = 0; i < pts.size(); ++i) pts[i] += offset;
                clonedG.setPenPoints(pts);
            }
            newGraphics.append(clonedG);
        }
    }

    if (!newMolecules.isEmpty() || !newGraphics.isEmpty()) {
        auto *cmd = new DuplicateSelectionCommand(&m_document, newMolecules, newGraphics);
        m_undoStack.push(cmd);
        for (uint64_t mId : cmd->newMoleculeIds()) {
            Molecule *m = m_document.molecule(mId);
            if (m) {
                for (const auto &at : m->atoms()) newlySelectedAtomIds.append(at.id());
                for (const auto &b : m->bonds()) newlySelectedBondIds.append(b.id());
            }
        }
        newlySelectedGraphicIds = cmd->newGraphicIds();
        m_selectedAtomIds = newlySelectedAtomIds;
        m_selectedBondIds = newlySelectedBondIds;
        m_selectedGraphicIds = newlySelectedGraphicIds;
        emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        emit documentModified();
    }
}

void ChemCanvas::alignSelection(int alignmentType) {
    if (m_selectedAtomIds.size() < 2 && (m_selectedAtomIds.size() + m_selectedGraphicIds.size()) < 2) return;

    // Check if multiple whole molecules are selected
    QSet<uint64_t> selectedMolIds;
    for (uint64_t aId : m_selectedAtomIds) {
        uint64_t mId = 0;
        if (m_document.findAtom(aId, &mId)) selectedMolIds.insert(mId);
    }
    bool wholeMolecules = (selectedMolIds.size() >= 2);
    if (wholeMolecules) {
        for (uint64_t mId : selectedMolIds) {
            const Molecule *mol = m_document.molecule(mId);
            if (mol) {
                for (const auto &at : mol->atoms()) {
                    if (!m_selectedAtomIds.contains(at.id())) {
                        wholeMolecules = false;
                        break;
                    }
                }
            }
            if (!wholeMolecules) break;
        }
    }

    QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
    QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;

    if (wholeMolecules) {
        // Multi-molecule alignment by molecule bounding box / center
        double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
        QMap<uint64_t, QRectF> molBounds;
        for (uint64_t mId : selectedMolIds) {
            const Molecule *mol = m_document.molecule(mId);
            if (mol) {
                QRectF mb = mol->boundingRect();
                molBounds[mId] = mb;
                minX = std::min(minX, mb.left());
                maxX = std::max(maxX, mb.right());
                minY = std::min(minY, mb.top());
                maxY = std::max(maxY, mb.bottom());
            }
        }
        for (uint64_t mId : selectedMolIds) {
            Molecule *mol = m_document.molecule(mId);
            if (!mol) continue;
            QRectF mb = molBounds[mId];
            QPointF shift(0, 0);
            switch (alignmentType) {
                case 0: shift.setX(minX - mb.left()); break;
                case 1: shift.setX(((minX + maxX) / 2.0) - mb.center().x()); break;
                case 2: shift.setX(maxX - mb.right()); break;
                case 3: shift.setY(minY - mb.top()); break;
                case 4: shift.setY(((minY + maxY) / 2.0) - mb.center().y()); break;
                case 5: shift.setY(maxY - mb.bottom()); break;
            }
            for (const auto &at : mol->atoms()) {
                atomMoves[at.id()] = {at.position(), at.position() + shift};
            }
        }
    } else {
        // Individual atom alignment
        double minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
        for (uint64_t aId : m_selectedAtomIds) {
            Atom *at = m_document.findAtom(aId);
            if (at) {
                minX = std::min(minX, at->position().x());
                maxX = std::max(maxX, at->position().x());
                minY = std::min(minY, at->position().y());
                maxY = std::max(maxY, at->position().y());
            }
        }
        for (uint64_t gId : m_selectedGraphicIds) {
            GraphicObject *g = m_document.graphicObject(gId);
            if (g) {
                QRectF gb = g->boundingRect();
                minX = std::min(minX, gb.left());
                maxX = std::max(maxX, gb.right());
                minY = std::min(minY, gb.top());
                maxY = std::max(maxY, gb.bottom());
            }
        }

        for (uint64_t aId : m_selectedAtomIds) {
            Atom *at = m_document.findAtom(aId);
            if (at) {
                QPointF oldP = at->position();
                QPointF newP = oldP;
                switch (alignmentType) {
                    case 0: newP.setX(minX); break;
                    case 1: newP.setX((minX + maxX) / 2.0); break;
                    case 2: newP.setX(maxX); break;
                    case 3: newP.setY(minY); break;
                    case 4: newP.setY((minY + maxY) / 2.0); break;
                    case 5: newP.setY(maxY); break;
                }
                atomMoves[aId] = {oldP, newP};
            }
        }

        for (uint64_t gId : m_selectedGraphicIds) {
            GraphicObject *g = m_document.graphicObject(gId);
            if (g) {
                GraphicObject oldG = *g;
                GraphicObject newG = *g;
                QPointF p = newG.position();
                switch (alignmentType) {
                    case 0: p.setX(minX); break;
                    case 1: p.setX((minX + maxX) / 2.0); break;
                    case 2: p.setX(maxX); break;
                    case 3: p.setY(minY); break;
                    case 4: p.setY((minY + maxY) / 2.0); break;
                    case 5: p.setY(maxY); break;
                }
                newG.setPosition(p);
                graphicMoves[gId] = {oldG, newG};
            }
        }
    }

    if (!atomMoves.isEmpty() || !graphicMoves.isEmpty()) {
        m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, {}, "Align Selection"));
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        emit documentModified();
    }
}

void ChemCanvas::distributeSelection(bool vertical) {
    if (m_selectedAtomIds.size() < 3 && (m_selectedAtomIds.size() + m_selectedGraphicIds.size()) < 3) return;

    QList<QPair<double, uint64_t>> sorted;
    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) {
            sorted.append({vertical ? at->position().y() : at->position().x(), aId});
        }
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b){ return a.first < b.first; });

    double minCoord = sorted.first().first;
    double maxCoord = sorted.last().first;
    double step = (maxCoord - minCoord) / (sorted.size() - 1);

    QMap<uint64_t, QPair<QPointF, QPointF>> moves;
    for (int i = 0; i < sorted.size(); ++i) {
        Atom *at = m_document.findAtom(sorted[i].second);
        if (at) {
            QPointF oldP = at->position();
            QPointF newP = oldP;
            if (vertical) newP.setY(minCoord + i * step);
            else newP.setX(minCoord + i * step);
            moves[sorted[i].second] = {oldP, newP};
        }
    }

    if (!moves.isEmpty()) {
        m_undoStack.push(new TransformSelectionCommand(&m_document, moves, {}, {}, "Distribute Selection"));
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        emit documentModified();
    }
}

void ChemCanvas::flipSelection(bool vertical) {
    if (m_selectedAtomIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;

    QRectF bounds = selectionBoundingRect();
    if (bounds.isEmpty()) return;
    QPointF center = bounds.center();

    QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) {
            QPointF oldP = at->position();
            QPointF newP = oldP;
            if (vertical) newP.setY(2.0 * center.y() - oldP.y());
            else newP.setX(2.0 * center.x() - oldP.x());
            atomMoves[aId] = {oldP, newP};
        }
    }

    // Invert stereobonds: Wedge <-> HashedWedge
    QMap<uint64_t, QPair<BondStyle, BondStyle>> bondStyleChanges;
    for (const auto &mol : m_document.molecules()) {
        for (const auto &b : mol.bonds()) {
            bool a1Sel = m_selectedAtomIds.contains(b.atom1Id());
            bool a2Sel = m_selectedAtomIds.contains(b.atom2Id());
            if (a1Sel && a2Sel) {
                if (b.style() == BondStyle::Wedge) {
                    bondStyleChanges[b.id()] = {BondStyle::Wedge, BondStyle::HashedWedge};
                } else if (b.style() == BondStyle::HashedWedge) {
                    bondStyleChanges[b.id()] = {BondStyle::HashedWedge, BondStyle::Wedge};
                }
            }
        }
    }

    QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;
    for (uint64_t gId : m_selectedGraphicIds) {
        GraphicObject *g = m_document.graphicObject(gId);
        if (g) {
            GraphicObject oldG = *g;
            GraphicObject newG = *g;
            QPointF p = newG.position();
            if (vertical) p.setY(2.0 * center.y() - p.y());
            else p.setX(2.0 * center.x() - p.x());
            newG.setPosition(p);
            if (newG.type() == GraphicObjectType::PenCurve) {
                QPolygonF pts = newG.penPoints();
                for (int i = 0; i < pts.size(); ++i) {
                    if (vertical) pts[i].setY(2.0 * center.y() - pts[i].y());
                    else pts[i].setX(2.0 * center.x() - pts[i].x());
                }
                newG.setPenPoints(pts);
            }
            graphicMoves[gId] = {oldG, newG};
        }
    }

    if (!atomMoves.isEmpty() || !graphicMoves.isEmpty() || !bondStyleChanges.isEmpty()) {
        m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, bondStyleChanges,
                                                       vertical ? "Flip Vertical" : "Flip Horizontal"));
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        emit documentModified();
    }
}

void ChemCanvas::rotateSelection(double angleDegrees) {
    rotateSelectionAroundPivot(angleDegrees, pivotPoint());
}

void ChemCanvas::rotateSelectionAroundPivot(double angleDegrees, const QPointF &pivot) {
    if (m_selectedAtomIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;

    double rad = qDegreesToRadians(angleDegrees);
    double cosA = std::cos(rad);
    double sinA = std::sin(rad);

    QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) {
            QPointF oldP = at->position();
            double dx = oldP.x() - pivot.x();
            double dy = oldP.y() - pivot.y();
            QPointF newP(pivot.x() + dx * cosA - dy * sinA,
                         pivot.y() + dx * sinA + dy * cosA);
            atomMoves[aId] = {oldP, newP};
        }
    }

    QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;
    for (uint64_t gId : m_selectedGraphicIds) {
        GraphicObject *g = m_document.graphicObject(gId);
        if (g) {
            GraphicObject oldG = *g;
            GraphicObject newG = *g;
            double dx = oldG.position().x() - pivot.x();
            double dy = oldG.position().y() - pivot.y();
            QPointF newP(pivot.x() + dx * cosA - dy * sinA,
                         pivot.y() + dx * sinA + dy * cosA);
            newG.setPosition(newP);
            newG.setRotation(newG.rotation() + angleDegrees);
            if (newG.type() == GraphicObjectType::PenCurve) {
                QPolygonF pts = newG.penPoints();
                for (int i = 0; i < pts.size(); ++i) {
                    double px = pts[i].x() - pivot.x();
                    double py = pts[i].y() - pivot.y();
                    pts[i] = QPointF(pivot.x() + px * cosA - py * sinA,
                                     pivot.y() + px * sinA + py * cosA);
                }
                newG.setPenPoints(pts);
            }
            graphicMoves[gId] = {oldG, newG};
        }
    }

    if (!atomMoves.isEmpty() || !graphicMoves.isEmpty()) {
        m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, {}, "Rotate Selection"));
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        emit documentModified();
    }
}

void ChemCanvas::scaleSelection(double sx, double sy, const QPointF &anchor) {
    if (m_selectedAtomIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;

    QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
    for (uint64_t aId : m_selectedAtomIds) {
        Atom *at = m_document.findAtom(aId);
        if (at) {
            QPointF oldP = at->position();
            QPointF newP = anchor + QPointF((oldP.x() - anchor.x()) * sx, (oldP.y() - anchor.y()) * sy);
            atomMoves[aId] = {oldP, newP};
        }
    }

    QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;
    for (uint64_t gId : m_selectedGraphicIds) {
        GraphicObject *g = m_document.graphicObject(gId);
        if (g) {
            GraphicObject oldG = *g;
            GraphicObject newG = *g;
            QPointF oldP = oldG.position();
            QPointF newP = anchor + QPointF((oldP.x() - anchor.x()) * sx, (oldP.y() - anchor.y()) * sy);
            newG.setPosition(newP);
            if (newG.type() == GraphicObjectType::PenCurve) {
                QPolygonF pts = newG.penPoints();
                for (int i = 0; i < pts.size(); ++i) {
                    pts[i] = anchor + QPointF((pts[i].x() - anchor.x()) * sx, (pts[i].y() - anchor.y()) * sy);
                }
                newG.setPenPoints(pts);
            }
            graphicMoves[gId] = {oldG, newG};
        }
    }

    if (!atomMoves.isEmpty() || !graphicMoves.isEmpty()) {
        m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, {}, "Scale Selection"));
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        emit documentModified();
    }
}

QPointF ChemCanvas::pivotPoint() const {
    if (m_hasCustomPivot) return m_pivotPoint;
    QRectF bounds = selectionBoundingRect();
    if (!bounds.isEmpty()) return bounds.center();
    return QPointF(0, 0);
}

void ChemCanvas::setPivotPoint(const QPointF &pt) {
    m_pivotPoint = pt;
    m_hasCustomPivot = true;
    viewport()->update();
}

void ChemCanvas::resetPivotPoint() {
    m_hasCustomPivot = false;
    QRectF bounds = selectionBoundingRect();
    if (!bounds.isEmpty()) m_pivotPoint = bounds.center();
    viewport()->update();
}

SelectionHandle ChemCanvas::hitTestHandles(const QPointF &scenePos) const {
    if (m_selectedAtomIds.size() <= 1 && m_selectedBondIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return SelectionHandle::None;
    QRectF bounds = selectionBoundingRect();
    if (bounds.isEmpty()) return SelectionHandle::None;

    // Rotation handle
    QPointF tc((bounds.left() + bounds.right()) / 2.0, bounds.top());
    QPointF rotHandle(tc.x(), tc.y() - 20.0);
    if (std::hypot(scenePos.x() - rotHandle.x(), scenePos.y() - rotHandle.y()) <= 8.0) {
        return SelectionHandle::Rotate;
    }

    // Pivot point
    QPointF piv = pivotPoint();
    if (std::hypot(scenePos.x() - piv.x(), scenePos.y() - piv.y()) <= 8.0) {
        return SelectionHandle::Pivot;
    }

    // 8 resize handles
    double hr = 7.0;
    auto isNear = [scenePos, hr](const QPointF &p) {
        return std::hypot(scenePos.x() - p.x(), scenePos.y() - p.y()) <= hr;
    };

    if (isNear(bounds.topLeft())) return SelectionHandle::TopLeft;
    if (isNear(tc)) return SelectionHandle::TopCenter;
    if (isNear(bounds.topRight())) return SelectionHandle::TopRight;
    if (isNear(QPointF(bounds.right(), (bounds.top() + bounds.bottom()) / 2.0))) return SelectionHandle::RightCenter;
    if (isNear(bounds.bottomRight())) return SelectionHandle::BottomRight;
    if (isNear(QPointF((bounds.left() + bounds.right()) / 2.0, bounds.bottom()))) return SelectionHandle::BottomCenter;
    if (isNear(bounds.bottomLeft())) return SelectionHandle::BottomLeft;
    if (isNear(QPointF(bounds.left(), (bounds.top() + bounds.bottom()) / 2.0))) return SelectionHandle::LeftCenter;

    return SelectionHandle::None;
}

void ChemCanvas::setFixedLengths(bool fixed) {
    m_fixedLengths = fixed;
}

void ChemCanvas::setFixedAngles(bool fixed) {
    m_fixedAngles = fixed;
    m_document.pageSetup().snapToAngle = fixed;
}

void ChemCanvas::setSnapToGrid(bool snap) {
    m_snapToGrid = snap;
    m_document.pageSetup().snapToGrid = snap;
    viewport()->update();
}

void ChemCanvas::setGridSpacing(double spacing) {
    m_gridSpacing = spacing;
    m_document.pageSetup().gridSize = spacing;
    viewport()->update();
}

void ChemCanvas::setStandardBondLength(double len) {
    m_standardBondLength = len;
    m_document.style().standardBondLength = len;
}

void ChemCanvas::rebuildScene() {
    ensureSceneEncompasses(m_document.boundingRect());
    viewport()->update();
}

QRectF ChemCanvas::selectionBoundingRect() const {
    QRectF bounds;
    for (uint64_t aId : m_selectedAtomIds) {
        const Atom *at = m_document.findAtom(aId);
        if (at) bounds = bounds.united(QRectF(at->position().x() - 10, at->position().y() - 10, 20, 20));
    }
    for (uint64_t bId : m_selectedBondIds) {
        const Bond *b = m_document.findBond(bId);
        if (b) {
            const Atom *a1 = m_document.findAtom(b->atom1Id());
            const Atom *a2 = m_document.findAtom(b->atom2Id());
            if (a1 && a2) {
                bounds = bounds.united(QRectF(a1->position(), a2->position()).normalized().adjusted(-10, -10, 10, 10));
            }
        }
    }
    for (uint64_t gId : m_selectedGraphicIds) {
        const GraphicObject *g = m_document.graphicObject(gId);
        if (g) bounds = bounds.united(g->boundingRect().adjusted(-4, -4, 4, 4));
    }
    return bounds;
}

void ChemCanvas::pasteAnnotation(const QString &text, const QString &title) {
    if (text.trimmed().isEmpty()) return;
    QRectF selBounds = selectionBoundingRect();
    QPointF pos;
    if (!selBounds.isEmpty()) {
        pos = QPointF(selBounds.left(), selBounds.bottom() + 25.0);
    } else {
        QRectF docBounds = m_document.boundingRect();
        if (!docBounds.isEmpty()) {
            pos = QPointF(docBounds.left(), docBounds.bottom() + 30.0);
        } else {
            pos = QPointF(200, 300);
        }
    }
    QString fullText = title.isEmpty() ? text : QString("%1\n%2").arg(title, text);
    GraphicObject ann(0, GraphicObjectType::Text);
    ann.setPosition(pos);
    ann.setText(fullText);
    QString richText = "<html><body style=\"margin:0\">";
    const QStringList lines = fullText.split('\n');
    for (const QString &line : lines) {
        richText += QString("<p style=\"margin:0\">%1</p>").arg(line.toHtmlEscaped());
    }
    richText += "</body></html>";
    ann.setRichText(richText);
    ann.setFontSize(10.0);
    ann.setColor(Qt::black);
    m_undoStack.push(new AddGraphicObjectCommand(&m_document, ann));
    rebuildScene();
    viewport()->update();
}

QPointF ChemCanvas::snapPoint(const QPointF &pos, const QPointF &origin, bool angleSnap) const {
    QPointF delta = pos - origin;
    double dist = std::hypot(delta.x(), delta.y());
    if (dist < 1.0) return pos;

    // Fixed bond length snapping (28.0 pt standard ChemDraw bond length)
    if (m_fixedLengths && dist > 5.0) {
        dist = m_standardBondLength;
    }

    if (!m_fixedAngles || !angleSnap) {
        if (m_snapToGrid) {
            double g = m_gridSpacing;
            return QPointF(std::round(pos.x() / g) * g, std::round(pos.y() / g) * g);
        }
        double rawLen = std::hypot(delta.x(), delta.y());
        return origin + (dist / (rawLen > 1e-4 ? rawLen : 1.0)) * delta;
    }

    double angleRad = std::atan2(delta.y(), delta.x());
    double angleDeg = qRadiansToDegrees(angleRad);
    if (angleDeg < 0) angleDeg += 360.0;

    double inc = m_document.pageSetup().angleSnapIncrement; // standard 15 degrees
    if (inc < 1.0) inc = 15.0;
    double snappedDeg = std::round(angleDeg / inc) * inc;
    double snappedRad = qDegreesToRadians(snappedDeg);

    return origin + QPointF(std::cos(snappedRad) * dist, std::sin(snappedRad) * dist);
}

uint64_t ChemCanvas::hitTestAtom(const QPointF &scenePos, double radius, uint64_t *outMolId) const {
    uint64_t bestId = 0;
    uint64_t bestMolId = 0;
    double bestDist = radius;
    for (auto it = m_document.molecules().begin(); it != m_document.molecules().end(); ++it) {
        if (!it.value().isVisible()) continue;
        for (const auto &at : it.value().atoms()) {
            double d = std::hypot(at.position().x() - scenePos.x(), at.position().y() - scenePos.y());
            if (d <= bestDist) {
                bestDist = d;
                bestId = at.id();
                bestMolId = it.key();
            }
        }
    }
    if (outMolId) *outMolId = bestMolId;
    return bestId;
}

ChemCanvas::AtomHitResult ChemCanvas::hitTestAtomResult(const QPointF &scenePos, double radius) const {
    AtomHitResult res;
    res.atomId = hitTestAtom(scenePos, radius, &res.moleculeId);
    return res;
}

uint64_t ChemCanvas::hitTestBond(const QPointF &scenePos, double radius) const {
    uint64_t bestId = 0;
    double bestDist = radius;
    for (const auto &mol : m_document.molecules()) {
        if (!mol.isVisible()) continue;
        for (const auto &b : mol.bonds()) {
            const Atom *a1 = mol.atom(b.atom1Id());
            const Atom *a2 = mol.atom(b.atom2Id());
            if (!a1 || !a2) continue;

            QPointF p1 = a1->position();
            QPointF p2 = a2->position();
            QPointF v = p2 - p1;
            double lenSq = v.x() * v.x() + v.y() * v.y();
            if (lenSq < 1e-4) continue;

            double t = std::clamp(((scenePos.x() - p1.x()) * v.x() + (scenePos.y() - p1.y()) * v.y()) / lenSq, 0.0, 1.0);
            QPointF proj = p1 + t * v;
            double d = std::hypot(scenePos.x() - proj.x(), scenePos.y() - proj.y());
            if (d <= bestDist) {
                bestDist = d;
                bestId = b.id();
            }
        }
    }
    return bestId;
}

uint64_t ChemCanvas::hitTestGraphic(const QPointF &scenePos) const {
    for (const auto &g : m_document.graphicObjects()) {
        if (g.isVisible() && g.boundingRect().contains(scenePos)) return g.id();
    }
    return 0;
}

void ChemCanvas::mousePressEvent(QMouseEvent *event) {
    QPointF sPos = mapToScene(event->pos());
    m_dragStartScenePos = sPos;
    m_dragCurrentScenePos = sPos;
    m_clickedBondId = 0;

    // Commit inline label editor if clicking outside it
    QWidget *activeEditor = m_editingAtomId != 0
        ? static_cast<QWidget *>(m_inlineLabelEditor)
        : static_cast<QWidget *>(m_inlineGraphicTextEditor);
    if (activeEditor && activeEditor->isVisible()) {
        if (!activeEditor->geometry().contains(event->pos())) {
            commitInlineLabelEditor();
        }
    }

    // Pan with spacebar or middle button
    if (event->button() == Qt::MiddleButton || (event->button() == Qt::LeftButton && m_spaceBarPressed)) {
        m_isPanning = true;
        m_panStartPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    if (event->button() == Qt::LeftButton) {
        m_isDragging = true;

        if (m_currentTool == CanvasTool::SelectMarquee || m_currentTool == CanvasTool::SelectLasso) {
            uint64_t hitA = hitTestAtom(sPos);
            uint64_t hitB = hitTestBond(sPos);
            uint64_t hitG = hitTestGraphic(sPos);

            // 1. Check handle interaction
            SelectionHandle handle = hitTestHandles(sPos);
            if (handle == SelectionHandle::Rotate || (handle != SelectionHandle::None && hitA == 0 && hitB == 0)) {
                m_activeHandle = handle;
                m_transformStartAtomPos.clear();
                m_transformStartGraphics.clear();
                for (uint64_t aId : m_selectedAtomIds) {
                    Atom *at = m_document.findAtom(aId);
                    if (at) m_transformStartAtomPos[aId] = at->position();
                }
                for (uint64_t gId : m_selectedGraphicIds) {
                    GraphicObject *g = m_document.graphicObject(gId);
                    if (g) m_transformStartGraphics[gId] = *g;
                }
                m_origSelectionBounds = selectionBoundingRect();
                if (!m_hasCustomPivot) m_pivotPoint = m_origSelectionBounds.center();

                if (handle == SelectionHandle::Rotate) {
                    m_isRotating = true;
                    m_startRotationAngle = std::atan2(sPos.y() - m_pivotPoint.y(), sPos.x() - m_pivotPoint.x());
                    viewport()->update();
                    return;
                } else if (handle == SelectionHandle::Pivot) {
                    m_isMovingPivot = true;
                    viewport()->update();
                    return;
                } else {
                    m_isScaling = true;
                    switch (handle) {
                        case SelectionHandle::TopLeft: m_scaleAnchor = m_origSelectionBounds.bottomRight(); break;
                        case SelectionHandle::TopCenter: m_scaleAnchor = QPointF((m_origSelectionBounds.left() + m_origSelectionBounds.right()) / 2.0, m_origSelectionBounds.bottom()); break;
                        case SelectionHandle::TopRight: m_scaleAnchor = m_origSelectionBounds.bottomLeft(); break;
                        case SelectionHandle::RightCenter: m_scaleAnchor = QPointF(m_origSelectionBounds.left(), (m_origSelectionBounds.top() + m_origSelectionBounds.bottom()) / 2.0); break;
                        case SelectionHandle::BottomRight: m_scaleAnchor = m_origSelectionBounds.topLeft(); break;
                        case SelectionHandle::BottomCenter: m_scaleAnchor = QPointF((m_origSelectionBounds.left() + m_origSelectionBounds.right()) / 2.0, m_origSelectionBounds.top()); break;
                        case SelectionHandle::BottomLeft: m_scaleAnchor = m_origSelectionBounds.topRight(); break;
                        case SelectionHandle::LeftCenter: m_scaleAnchor = QPointF(m_origSelectionBounds.right(), (m_origSelectionBounds.top() + m_origSelectionBounds.bottom()) / 2.0); break;
                        default: break;
                    }
                    viewport()->update();
                    return;
                }
            }

            // 2. Alt+Drag Duplication
            if ((event->modifiers() & Qt::AltModifier) && (!m_selectedAtomIds.isEmpty() || !m_selectedGraphicIds.isEmpty())) {
                QRectF b = selectionBoundingRect();
                bool clickedOnSelection = (hitA && m_selectedAtomIds.contains(hitA)) ||
                                          (hitB && m_selectedBondIds.contains(hitB)) ||
                                          (hitG && m_selectedGraphicIds.contains(hitG)) ||
                                          b.contains(sPos);
                if (clickedOnSelection) {
                    duplicateSelection();
                    m_transformStartAtomPos.clear();
                    m_transformStartGraphics.clear();
                    for (uint64_t aId : m_selectedAtomIds) {
                        Atom *at = m_document.findAtom(aId);
                        if (at) m_transformStartAtomPos[aId] = at->position();
                    }
                    for (uint64_t gId : m_selectedGraphicIds) {
                        GraphicObject *g = m_document.graphicObject(gId);
                        if (g) m_transformStartGraphics[gId] = *g;
                    }
                    viewport()->update();
                    return;
                }
            }

            // 3. Object click test
            if (hitA != 0) {
                if (event->modifiers() & Qt::ShiftModifier) {
                    selectAtom(hitA, true);
                } else if (!m_selectedAtomIds.contains(hitA)) {
                    selectAtom(hitA, false);
                }
            } else if (hitB != 0) {
                if (event->modifiers() & Qt::ShiftModifier) {
                    selectBond(hitB, true);
                } else if (!m_selectedBondIds.contains(hitB)) {
                    selectBond(hitB, false);
                }
            } else if (hitG != 0) {
                if (event->modifiers() & Qt::ShiftModifier) {
                    selectGraphic(hitG, true);
                } else if (!m_selectedGraphicIds.contains(hitG)) {
                    selectGraphic(hitG, false);
                }
            } else {
                // Check if user clicked inside existing selection bounding rect to drag it
                QRectF selBounds = selectionBoundingRect();
                bool hasSelection = !m_selectedAtomIds.isEmpty() || !m_selectedGraphicIds.isEmpty();
                if (hasSelection && selBounds.contains(sPos)) {
                    // Clicked inside existing selection! Maintain selection and prepare to drag
                } else {
                    // Click on empty space
                    if (m_currentTool == CanvasTool::SelectMarquee) {
                        if (!(event->modifiers() & Qt::ShiftModifier)) {
                            clearSelection();
                        }
                        m_isMarqueeSelecting = true;
                        m_marqueeRect = QRectF(sPos, sPos);
                    } else if (m_currentTool == CanvasTool::SelectLasso) {
                        if (m_isPolygonLassoActive) {
                            if (!m_polygonLassoPoints.isEmpty() &&
                                std::hypot(sPos.x() - m_polygonLassoPoints.first().x(), sPos.y() - m_polygonLassoPoints.first().y()) < 10.0) {
                                selectObjectsInPolygon(m_polygonLassoPoints, event->modifiers() & Qt::ShiftModifier);
                                m_polygonLassoPoints.clear();
                                m_isPolygonLassoActive = false;
                                viewport()->update();
                                return;
                            }
                            m_polygonLassoPoints.append(sPos);
                            viewport()->update();
                            return;
                        } else {
                            if (!(event->modifiers() & Qt::ShiftModifier)) {
                                clearSelection();
                            }
                            m_lassoPolygon.clear();
                            m_lassoPolygon.append(sPos);
                        }
                    }
                }
            }

            // Cache starting positions for live drag
            m_transformStartAtomPos.clear();
            m_transformStartGraphics.clear();
            for (uint64_t aId : m_selectedAtomIds) {
                Atom *at = m_document.findAtom(aId);
                if (at) m_transformStartAtomPos[aId] = at->position();
            }
            for (uint64_t gId : m_selectedGraphicIds) {
                GraphicObject *g = m_document.graphicObject(gId);
                if (g) m_transformStartGraphics[gId] = *g;
            }
        } else if (m_currentTool == CanvasTool::Eraser) {
            uint64_t hitA = hitTestAtom(sPos);
            uint64_t hitB = hitTestBond(sPos);
            uint64_t hitG = hitTestGraphic(sPos);
            if (hitA != 0) {
                m_undoStack.push(new DeleteSelectionCommand(&m_document, {hitA}, {}, {}));
            } else if (hitB != 0) {
                m_undoStack.push(new DeleteSelectionCommand(&m_document, {}, {hitB}, {}));
            } else if (hitG != 0) {
                m_undoStack.push(new DeleteSelectionCommand(&m_document, {}, {}, {hitG}));
            }
        } else if (m_currentTool == CanvasTool::Atom) {
            handleAtomToolClick(sPos);
        } else if (isBondTool(m_currentTool) || m_currentTool == CanvasTool::AcyclicChain) {
            m_dragStartMolId = 0;
            m_dragStartAtomId = hitTestAtom(sPos, 12.0, &m_dragStartMolId);
            m_clickedBondId = (m_dragStartAtomId == 0) ? hitTestBond(sPos) : 0;
        } else if (m_currentTool == CanvasTool::StructurePerspective) {
            uint64_t hitA = hitTestAtom(sPos);
            uint64_t molId = 0;
            if (hitA != 0) {
                m_document.findAtom(hitA, &molId);
            } else if (!m_document.molecules().isEmpty()) {
                molId = m_document.molecules().first().id();
            }
            Molecule *mol = m_document.molecule(molId);
            if (mol && !mol->isEmpty()) {
                m_isPerspectiveDragging = true;
                m_perspectiveCenter = mol->center();
                m_perspective3DOrig.clear();
                m_dragStartAtomPositions.clear();
                for (const auto &at : mol->atoms()) {
                    m_perspective3DOrig[at.id()] = {at.position().x() - m_perspectiveCenter.x(),
                                                    at.position().y() - m_perspectiveCenter.y(),
                                                    0.0};
                    m_dragStartAtomPositions[at.id()] = at.position();
                }
            }
        } else if (m_currentTool == CanvasTool::MassFragmentation) {
            m_liveFragCutLine = QLineF(sPos, sPos);
        } else if (m_currentTool == CanvasTool::Pen) {
            m_livePenPoints.clear();
            m_livePenPoints.append(sPos);
        } else if (m_currentTool == CanvasTool::OrbitalTool) {
            uint64_t hitA = hitTestAtom(sPos);
            handleOrbitalStamp(sPos, hitA, OrbitalType::P);
        } else if (m_currentTool == CanvasTool::SequenceTool || m_currentTool == CanvasTool::SequenceAminoAcid) {
            handleSequenceStamp(sPos, "peptide");
        } else if (m_currentTool == CanvasTool::SequenceDNA) {
            handleSequenceStamp(sPos, "dna");
        } else if (m_currentTool == CanvasTool::SequenceRNA) {
            handleSequenceStamp(sPos, "rna");
        } else if (m_currentTool == CanvasTool::SequenceHELM) {
            handleSequenceStamp(sPos, "helm");
        } else if (m_currentTool == CanvasTool::BioTemplateFlask) {
            pasteAnnotation("[Erlenmeyer Flask 250mL]", "Glassware");
        } else if (m_currentTool == CanvasTool::BioTemplateBeaker) {
            pasteAnnotation("[Beaker 100mL]", "Glassware");
        } else if (m_currentTool == CanvasTool::BioTemplateCondenser) {
            pasteAnnotation("[Reflux Condenser]", "Glassware");
        } else if (m_currentTool == CanvasTool::BioTemplateCell) {
            pasteAnnotation("[Animal Cell Membrane & Nucleus]", "BioDraw");
        } else if (m_currentTool == CanvasTool::BioTemplateMembrane) {
            pasteAnnotation("[Phospholipid Bilayer Membrane]", "BioDraw");
        } else if (m_currentTool == CanvasTool::BioTemplateAntibody) {
            pasteAnnotation("[IgG Antibody]", "BioDraw");
        } else if (m_currentTool == CanvasTool::BioTemplateReceptor) {
            pasteAnnotation("[GPCR 7-TM Receptor]", "BioDraw");
        } else if (m_currentTool == CanvasTool::QueryTools) {
            uint64_t hitA = hitTestAtom(sPos);
            uint64_t hitB = hitTestBond(sPos);
            handleQueryStamp(sPos, hitA, hitB, "A");
        } else if (m_currentTool == CanvasTool::TemplatesTool) {
            handleTemplateStamp(sPos, "Norbornane");
            if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee);
        } else if (m_currentTool == CanvasTool::RingChair1) {
            handleChairRingStamp(sPos, 1);
            if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee);
        } else if (m_currentTool == CanvasTool::RingChair2) {
            handleChairRingStamp(sPos, 2);
            if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee);
        } else if (m_currentTool == CanvasTool::RingCyclopentadiene) {
            handleCyclopentadieneStamp(sPos);
            if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee);
        } else if (m_currentTool == CanvasTool::ChargePositive || m_currentTool == CanvasTool::ChargeNegative ||
                   m_currentTool == CanvasTool::ChemicalSymbols || m_currentTool == CanvasTool::ChargeRadical ||
                   m_currentTool == CanvasTool::ChargeLonePair || m_currentTool == CanvasTool::ChargeRadicalCation ||
                   m_currentTool == CanvasTool::ChargeRadicalAnion) {
            uint64_t hitA = hitTestAtom(sPos);
            if (hitA != 0) {
                Atom *at = m_document.findAtom(hitA);
                if (at) {
                    if (m_currentTool == CanvasTool::ChargeNegative) {
                        m_undoStack.push(new ChangeAtomElementCommand(&m_document, hitA, at->element(), at->formalCharge() - 1));
                    } else if (m_currentTool == CanvasTool::ChargeRadical) {
                        at->setRadical(at->radical() != RadicalType::None ? RadicalType::None : RadicalType::Monoradical);
                        viewport()->update();
                    } else if (m_currentTool == CanvasTool::ChargeLonePair) {
                        GraphicObject lp(0, GraphicObjectType::LonePair);
                        lp.setPosition(at->position() + QPointF(0, -12));
                        m_undoStack.push(new AddGraphicObjectCommand(&m_document, lp));
                    } else if (m_currentTool == CanvasTool::ChargeRadicalCation) {
                        m_undoStack.push(new ChangeAtomElementCommand(&m_document, hitA, at->element(), at->formalCharge() + 1));
                        at->setRadical(RadicalType::Monoradical);
                        viewport()->update();
                    } else if (m_currentTool == CanvasTool::ChargeRadicalAnion) {
                        m_undoStack.push(new ChangeAtomElementCommand(&m_document, hitA, at->element(), at->formalCharge() - 1));
                        at->setRadical(RadicalType::Monoradical);
                        viewport()->update();
                    } else {
                        m_undoStack.push(new ChangeAtomElementCommand(&m_document, hitA, at->element(), at->formalCharge() + 1));
                    }
                }
            } else {
                // Empty space placement
                GraphicObject sym(0, GraphicObjectType::Text);
                sym.setPosition(sPos);
                sym.setFontSize(14);
                sym.setBold(true);
                if (m_currentTool == CanvasTool::ChargePositive) sym.setText("⊕");
                else if (m_currentTool == CanvasTool::ChargeNegative) sym.setText("⊖");
                else if (m_currentTool == CanvasTool::ChargeRadical) sym.setText("•");
                else if (m_currentTool == CanvasTool::ChargeLonePair) sym.setText(":");
                else if (m_currentTool == CanvasTool::ChargeRadicalCation) sym.setText("•⁺");
                else if (m_currentTool == CanvasTool::ChargeRadicalAnion) sym.setText("•⁻");
                else sym.setText("⊕");
                m_undoStack.push(new AddGraphicObjectCommand(&m_document, sym));
            }
        } else if (m_currentTool == CanvasTool::Ring3) { handleRingStamp(sPos, 3); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::Ring4) { handleRingStamp(sPos, 4); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::Ring5) { handleRingStamp(sPos, 5); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::Ring6) { handleRingStamp(sPos, 6); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::Ring7) { handleRingStamp(sPos, 7); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::Ring8) { handleRingStamp(sPos, 8); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::RingBenzene) { handleRingStamp(sPos, 6, true); if (m_autoRevertTools) setTool(CanvasTool::SelectMarquee); }
        else if (m_currentTool == CanvasTool::TLCPlate) handleTlcStamp(sPos);
        else if (m_currentTool == CanvasTool::PlasmidMap) handlePlasmidStamp(sPos);
        else if (m_currentTool == CanvasTool::TextAnnotation) {
            uint64_t hitA = hitTestAtom(sPos);
            if (hitA != 0) {
                openInlineLabelEditor(hitA);
                return;
            }
            openInlineNewTextEditor(sPos);
        }
    }
    viewport()->update();
}

void ChemCanvas::mouseMoveEvent(QMouseEvent *event) {
    QPointF sPos = mapToScene(event->pos());
    m_dragCurrentScenePos = sPos;
    emit mouseMovedCoordinates(sPos);

    QPointF delta = sPos - m_dragStartScenePos;
    double dist = std::hypot(delta.x(), delta.y());
    double angle = std::atan2(-delta.y(), delta.x()) * 180.0 / M_PI;
    if (angle < 0) angle += 360.0;
    emit mouseTrackingInfo(sPos, delta, angle, dist);

    if (m_showCrosshairs || m_showRulers) {
        viewport()->update();
    }

    if (m_isPanning) {
        QPoint delta = event->pos() - m_panStartPoint;
        m_panStartPoint = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        return;
    }

    if (m_isRotating) {
        double currAngleRad = std::atan2(sPos.y() - m_pivotPoint.y(), sPos.x() - m_pivotPoint.x());
        double deltaAngleDeg = qRadiansToDegrees(currAngleRad - m_startRotationAngle);
        if (event->modifiers() & Qt::ShiftModifier || m_fixedAngles) {
            deltaAngleDeg = std::round(deltaAngleDeg / 15.0) * 15.0;
        }
        double rad = qDegreesToRadians(deltaAngleDeg);
        double cosA = std::cos(rad);
        double sinA = std::sin(rad);

        for (auto it = m_transformStartAtomPos.begin(); it != m_transformStartAtomPos.end(); ++it) {
            Atom *at = m_document.findAtom(it.key());
            if (at) {
                double dx = it.value().x() - m_pivotPoint.x();
                double dy = it.value().y() - m_pivotPoint.y();
                at->setPosition(QPointF(m_pivotPoint.x() + dx * cosA - dy * sinA,
                                       m_pivotPoint.y() + dx * sinA + dy * cosA));
            }
        }
        for (auto it = m_transformStartGraphics.begin(); it != m_transformStartGraphics.end(); ++it) {
            GraphicObject *g = m_document.graphicObject(it.key());
            if (g) {
                double dx = it.value().position().x() - m_pivotPoint.x();
                double dy = it.value().position().y() - m_pivotPoint.y();
                g->setPosition(QPointF(m_pivotPoint.x() + dx * cosA - dy * sinA,
                                      m_pivotPoint.y() + dx * sinA + dy * cosA));
                g->setRotation(it.value().rotation() + deltaAngleDeg);
            }
        }
        emit statusMessage(QString("Rotate: %1° (Shift/Fixed: 15° snap)").arg(deltaAngleDeg, 0, 'f', 1));
        viewport()->update();
        return;
    }

    if (m_isMovingPivot) {
        m_pivotPoint = sPos;
        m_hasCustomPivot = true;
        emit statusMessage(QString("Pivot: (%1, %2)").arg(sPos.x(), 0, 'f', 1).arg(sPos.y(), 0, 'f', 1));
        viewport()->update();
        return;
    }

    if (m_isScaling) {
        double origW = m_origSelectionBounds.width();
        double origH = m_origSelectionBounds.height();
        double curW = std::abs(sPos.x() - m_scaleAnchor.x());
        double curH = std::abs(sPos.y() - m_scaleAnchor.y());

        double sx = (origW > 1e-3) ? curW / origW : 1.0;
        double sy = (origH > 1e-3) ? curH / origH : 1.0;

        if (m_activeHandle == SelectionHandle::TopCenter || m_activeHandle == SelectionHandle::BottomCenter) {
            sx = 1.0;
        } else if (m_activeHandle == SelectionHandle::LeftCenter || m_activeHandle == SelectionHandle::RightCenter) {
            sy = 1.0;
        } else if (event->modifiers() & Qt::ShiftModifier) {
            double s = (sx + sy) / 2.0;
            sx = s;
            sy = s;
        }

        for (auto it = m_transformStartAtomPos.begin(); it != m_transformStartAtomPos.end(); ++it) {
            Atom *at = m_document.findAtom(it.key());
            if (at) {
                QPointF p = m_scaleAnchor + QPointF((it.value().x() - m_scaleAnchor.x()) * sx,
                                                    (it.value().y() - m_scaleAnchor.y()) * sy);
                at->setPosition(p);
            }
        }
        for (auto it = m_transformStartGraphics.begin(); it != m_transformStartGraphics.end(); ++it) {
            GraphicObject *g = m_document.graphicObject(it.key());
            if (g) {
                QPointF p = m_scaleAnchor + QPointF((it.value().position().x() - m_scaleAnchor.x()) * sx,
                                                    (it.value().position().y() - m_scaleAnchor.y()) * sy);
                g->setPosition(p);
            }
        }
        emit statusMessage(QString("Scale: %1% x %2% (Shift: Proportional)").arg(sx * 100.0, 0, 'f', 1).arg(sy * 100.0, 0, 'f', 1));
        viewport()->update();
        return;
    }

    if (m_isPerspectiveDragging) {
        handlePerspectiveDrag(m_dragStartScenePos, sPos);
        return;
    }

    if (m_isDragging) {
        if (m_currentTool == CanvasTool::SelectMarquee && m_isMarqueeSelecting) {
            m_marqueeRect = QRectF(m_dragStartScenePos, sPos).normalized();
        } else if (m_currentTool == CanvasTool::SelectLasso && !m_isPolygonLassoActive) {
            m_lassoPolygon.append(sPos);
        } else if (m_currentTool == CanvasTool::MassFragmentation) {
            m_liveFragCutLine = QLineF(m_dragStartScenePos, sPos);
            viewport()->update();
            return;
        } else if (m_currentTool == CanvasTool::Pen) {
            m_livePenPoints.append(sPos);
            viewport()->update();
            return;
        } else if ((m_currentTool == CanvasTool::SelectMarquee || m_currentTool == CanvasTool::SelectLasso) && !m_selectedAtomIds.isEmpty()) {
            // Live dragging selected atoms / rubber-band deformation!
            QPointF rawDelta = sPos - m_dragStartScenePos;
            QPointF moveDelta = rawDelta;
            m_activeSmartGuides.clear();

            if (m_snapToGrid) {
                double g = m_gridSpacing;
                moveDelta.setX(std::round(moveDelta.x() / g) * g);
                moveDelta.setY(std::round(moveDelta.y() / g) * g);
            } else {
                // Smart alignment guides & dynamic snapping
                QList<double> refX, refY;
                for (const auto &mol : m_document.molecules()) {
                    for (const auto &at : mol.atoms()) {
                        if (!m_selectedAtomIds.contains(at.id())) {
                            refX.append(at.position().x());
                            refY.append(at.position().y());
                        }
                    }
                }
                double snapThreshold = 4.0;
                bool snappedX = false, snappedY = false;
                for (uint64_t aId : m_selectedAtomIds) {
                    if (!m_transformStartAtomPos.contains(aId)) continue;
                    QPointF origP = m_transformStartAtomPos[aId];
                    QPointF curCand = origP + moveDelta;
                    if (!snappedX) {
                        for (double rx : refX) {
                            if (std::abs(curCand.x() - rx) <= snapThreshold) {
                                moveDelta.setX(rx - origP.x());
                                m_activeSmartGuides.append(QLineF(rx, curCand.y() - 100, rx, curCand.y() + 100));
                                snappedX = true;
                                break;
                            }
                        }
                    }
                    if (!snappedY) {
                        for (double ry : refY) {
                            if (std::abs(curCand.y() - ry) <= snapThreshold) {
                                moveDelta.setY(ry - origP.y());
                                m_activeSmartGuides.append(QLineF(curCand.x() - 100, ry, curCand.x() + 100, ry));
                                snappedY = true;
                                break;
                            }
                        }
                    }
                    if (snappedX && snappedY) break;
                }
            }

            for (auto it = m_transformStartAtomPos.begin(); it != m_transformStartAtomPos.end(); ++it) {
                Atom *at = m_document.findAtom(it.key());
                if (at) at->setPosition(it.value() + moveDelta);
            }
            for (auto it = m_transformStartGraphics.begin(); it != m_transformStartGraphics.end(); ++it) {
                GraphicObject *g = m_document.graphicObject(it.key());
                if (g) g->setPosition(it.value().position() + moveDelta);
            }
            viewport()->update();
            return;
        }
    } else {
        if (m_isPolygonLassoActive) {
            viewport()->update();
        }

        // Hover feedback & Cursor shape updating
        SelectionHandle handle = hitTestHandles(sPos);
        m_hoveredHandle = handle;
        switch (handle) {
            case SelectionHandle::Rotate:
                setCursor(Qt::PointingHandCursor);
                break;
            case SelectionHandle::Pivot:
                setCursor(Qt::CrossCursor);
                break;
            case SelectionHandle::TopLeft:
            case SelectionHandle::BottomRight:
                setCursor(Qt::SizeFDiagCursor);
                break;
            case SelectionHandle::TopRight:
            case SelectionHandle::BottomLeft:
                setCursor(Qt::SizeBDiagCursor);
                break;
            case SelectionHandle::TopCenter:
            case SelectionHandle::BottomCenter:
                setCursor(Qt::SizeVerCursor);
                break;
            case SelectionHandle::LeftCenter:
            case SelectionHandle::RightCenter:
                setCursor(Qt::SizeHorCursor);
                break;
            case SelectionHandle::None:
                if (m_spaceBarPressed) {
                    setCursor(Qt::OpenHandCursor);
                } else if (!m_selectedAtomIds.isEmpty() && selectionBoundingRect().contains(sPos)) {
                    setCursor(Qt::SizeAllCursor);
                } else {
                    setCursor(Qt::ArrowCursor);
                }
                break;
        }

        updateHoverForScenePos(sPos);
    }
    viewport()->update();
}

void ChemCanvas::updateHoverForScenePos(const QPointF &sPos) {
    uint64_t oldHovA = m_hoveredAtomId;
    uint64_t oldHovB = m_hoveredBondId;
    m_hoveredAtomId = hitTestAtom(sPos);
    if (m_hoveredAtomId != 0) {
        m_hoveredBondId = 0;
    } else {
        m_hoveredBondId = hitTestBond(sPos);
    }
    m_hoveredGraphicId = hitTestGraphic(sPos);
    if (m_hoveredAtomId != oldHovA || m_hoveredBondId != oldHovB) {
        viewport()->update();
    }
}

void ChemCanvas::mouseReleaseEvent(QMouseEvent *event) {
    if (m_isPanning) {
        m_isPanning = false;
        setCursor(m_spaceBarPressed ? Qt::OpenHandCursor : Qt::ArrowCursor);
        return;
    }

    if (m_isRotating) {
        m_isRotating = false;
        m_activeHandle = SelectionHandle::None;
        QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
        for (auto it = m_transformStartAtomPos.begin(); it != m_transformStartAtomPos.end(); ++it) {
            Atom *at = m_document.findAtom(it.key());
            if (at && std::hypot(at->position().x() - it.value().x(), at->position().y() - it.value().y()) > 1e-2) {
                atomMoves[it.key()] = {it.value(), at->position()};
            }
        }
        QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;
        for (auto it = m_transformStartGraphics.begin(); it != m_transformStartGraphics.end(); ++it) {
            GraphicObject *g = m_document.graphicObject(it.key());
            if (g) {
                graphicMoves[it.key()] = {it.value(), *g};
            }
        }
        if (!atomMoves.isEmpty() || !graphicMoves.isEmpty()) {
            m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, {}, "Rotate Selection"));
            emit documentModified();
            ensureSceneEncompasses(selectionBoundingRect());
        }
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        return;
    }

    if (m_isMovingPivot) {
        m_isMovingPivot = false;
        m_activeHandle = SelectionHandle::None;
        viewport()->update();
        return;
    }

    if (m_isScaling) {
        m_isScaling = false;
        m_activeHandle = SelectionHandle::None;
        QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
        for (auto it = m_transformStartAtomPos.begin(); it != m_transformStartAtomPos.end(); ++it) {
            Atom *at = m_document.findAtom(it.key());
            if (at && std::hypot(at->position().x() - it.value().x(), at->position().y() - it.value().y()) > 1e-2) {
                atomMoves[it.key()] = {it.value(), at->position()};
            }
        }
        QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;
        for (auto it = m_transformStartGraphics.begin(); it != m_transformStartGraphics.end(); ++it) {
            GraphicObject *g = m_document.graphicObject(it.key());
            if (g) {
                graphicMoves[it.key()] = {it.value(), *g};
            }
        }
        if (!atomMoves.isEmpty() || !graphicMoves.isEmpty()) {
            m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, {}, "Scale Selection"));
            emit documentModified();
            ensureSceneEncompasses(selectionBoundingRect());
        }
        emit selectionBoundsChanged(selectionBoundingRect());
        viewport()->update();
        return;
    }

    if (m_isDragging) {
        m_isDragging = false;
        m_activeHandle = SelectionHandle::None;
        m_activeSmartGuides.clear();
        QPointF sPos = mapToScene(event->pos());

        if (m_currentTool == CanvasTool::SelectMarquee && m_isMarqueeSelecting) {
            m_isMarqueeSelecting = false;
            m_marqueeRect = QRectF(m_dragStartScenePos, sPos).normalized();
            bool shift = (event->modifiers() & Qt::ShiftModifier);
            if (!shift) {
                m_selectedAtomIds.clear();
                m_selectedBondIds.clear();
                m_selectedGraphicIds.clear();
            }
            for (const auto &mol : m_document.molecules()) {
                for (const auto &at : mol.atoms()) {
                    if (m_marqueeRect.contains(at.position())) {
                        if (!m_selectedAtomIds.contains(at.id())) m_selectedAtomIds.append(at.id());
                    }
                }
                for (const auto &b : mol.bonds()) {
                    const Atom *a1 = mol.atom(b.atom1Id());
                    const Atom *a2 = mol.atom(b.atom2Id());
                    if (a1 && a2 && m_marqueeRect.contains(a1->position()) && m_marqueeRect.contains(a2->position())) {
                        if (!m_selectedBondIds.contains(b.id())) m_selectedBondIds.append(b.id());
                    }
                }
            }
            for (const auto &g : m_document.graphicObjects()) {
                if (m_marqueeRect.contains(g.boundingRect()) || m_marqueeRect.contains(g.position())) {
                    if (!m_selectedGraphicIds.contains(g.id())) m_selectedGraphicIds.append(g.id());
                }
            }
            m_marqueeRect = QRectF();
            emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
            emit selectionBoundsChanged(selectionBoundingRect());
        } else if (m_currentTool == CanvasTool::SelectLasso && !m_isPolygonLassoActive) {
            QRectF polyBounds = m_lassoPolygon.boundingRect();
            if (m_lassoPolygon.size() >= 3 && (polyBounds.width() > 8.0 || polyBounds.height() > 8.0)) {
                selectObjectsInPolygon(m_lassoPolygon, event->modifiers() & Qt::ShiftModifier);
                m_lassoPolygon.clear();
            } else {
                m_isPolygonLassoActive = true;
                m_polygonLassoPoints.clear();
                m_polygonLassoPoints.append(m_dragStartScenePos);
                m_lassoPolygon.clear();
            }
        } else if (!m_transformStartAtomPos.isEmpty() || !m_transformStartGraphics.isEmpty()) {
            QMap<uint64_t, QPair<QPointF, QPointF>> atomMoves;
            for (auto it = m_transformStartAtomPos.begin(); it != m_transformStartAtomPos.end(); ++it) {
                Atom *at = m_document.findAtom(it.key());
                if (at && std::hypot(at->position().x() - it.value().x(), at->position().y() - it.value().y()) > 1e-2) {
                    atomMoves[it.key()] = {it.value(), at->position()};
                }
            }
            QMap<uint64_t, QPair<GraphicObject, GraphicObject>> graphicMoves;
            for (auto it = m_transformStartGraphics.begin(); it != m_transformStartGraphics.end(); ++it) {
                GraphicObject *g = m_document.graphicObject(it.key());
                if (g) {
                    graphicMoves[it.key()] = {it.value(), *g};
                }
            }
            if (!atomMoves.isEmpty() || !graphicMoves.isEmpty()) {
                m_undoStack.push(new TransformSelectionCommand(&m_document, atomMoves, graphicMoves, {}, "Move Selection"));
                emit documentModified();
                ensureSceneEncompasses(selectionBoundingRect());
            }
            m_transformStartAtomPos.clear();
            m_transformStartGraphics.clear();
            m_dragStartAtomPositions.clear();
        } else if (isBondTool(m_currentTool)) {
            double dragDist = std::hypot(sPos.x() - m_dragStartScenePos.x(), sPos.y() - m_dragStartScenePos.y());
            if (m_dragStartAtomId == 0 && m_clickedBondId != 0 && dragDist < 5.0) {
                // User clicked an existing bond: cycle order or change style to match selected tool
                Bond *b = m_document.findBond(m_clickedBondId);
                if (b) {
                    BondOrder nextOrder;
                    BondStyle nextStyle;
                    if (m_currentTool == CanvasTool::BondSingle) {
                        if (b->order() == BondOrder::Single) nextOrder = BondOrder::Double;
                        else if (b->order() == BondOrder::Double) nextOrder = BondOrder::Triple;
                        else nextOrder = BondOrder::Single;
                        nextStyle = BondStyle::Plain;
                    } else {
                        auto params = bondParamsForTool(m_currentTool);
                        nextOrder = params.first;
                        nextStyle = params.second;
                    }
                    m_undoStack.push(new ChangeBondOrderCommand(&m_document, m_clickedBondId, nextOrder, nextStyle));
                    emit documentModified();
                    rebuildScene();
                }
                m_clickedBondId = 0;
            } else {
                m_clickedBondId = 0;
                auto [order, style] = bondParamsForTool(m_currentTool);
                handleBondCreation(m_dragStartAtomId, sPos, order, style, m_dragStartMolId);
            }
        } else if (m_currentTool == CanvasTool::AcyclicChain) {
            handleChainDrag(m_dragStartScenePos, sPos);
        } else if (m_currentTool == CanvasTool::ReactionArrowForward) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::Forward);
        } else if (m_currentTool == CanvasTool::ReactionArrowEquilibrium) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::Equilibrium);
        } else if (m_currentTool == CanvasTool::ReactionArrowResonance) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::Resonance);
        } else if (m_currentTool == CanvasTool::ReactionArrowRetrosynthetic) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::Retrosynthetic);
        } else if (m_currentTool == CanvasTool::ReactionArrowReversible) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::Reversible);
        } else if (m_currentTool == CanvasTool::ReactionArrowNoReaction) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::NoReaction);
        } else if (m_currentTool == CanvasTool::ReactionArrowArc) {
            handleReactionArrowDrag(m_dragStartScenePos, sPos, ReactionArrowType::CurvedArc);
        } else if (m_currentTool == CanvasTool::CurvedArrow) {
            handleCurvedArrowDrag(m_dragStartScenePos, sPos, false);
        } else if (m_currentTool == CanvasTool::CurvedArrowFishhook) {
            handleCurvedArrowDrag(m_dragStartScenePos, sPos, true);
        } else if (m_currentTool == CanvasTool::BracketSquare || m_currentTool == CanvasTool::BracketPolymer) {
            handleBracketCreation(QRectF(m_dragStartScenePos, sPos).normalized(), BracketType::Polymer);
        } else if (m_currentTool == CanvasTool::BracketRound || m_currentTool == CanvasTool::BracketCharge) {
            handleBracketCreation(QRectF(m_dragStartScenePos, sPos).normalized(), BracketType::Round);
        } else if (m_currentTool == CanvasTool::BracketCurly) {
            handleBracketCreation(QRectF(m_dragStartScenePos, sPos).normalized(), BracketType::Curly);
        } else if (m_currentTool == CanvasTool::BracketTransitionState) {
            handleBracketCreation(QRectF(m_dragStartScenePos, sPos).normalized(), BracketType::TransitionState);
        } else if (m_currentTool == CanvasTool::ShapeLine) {
            handleShapeCreation(m_dragStartScenePos, sPos, ShapeType::Line);
        } else if (m_currentTool == CanvasTool::ShapeArc) {
            handleShapeCreation(m_dragStartScenePos, sPos, ShapeType::Arc);
        } else if (m_currentTool == CanvasTool::ShapeRoundedRectangle) {
            handleShapeCreation(m_dragStartScenePos, sPos, ShapeType::RoundedRect);
        } else if (m_currentTool == CanvasTool::MassFragmentation) {
            handleMassFragmentationCut(m_dragStartScenePos, sPos);
            m_liveFragCutLine = QLineF();
        } else if (m_currentTool == CanvasTool::Pen) {
            if (m_livePenPoints.size() > 1) {
                GraphicObject penObj(0, GraphicObjectType::PenCurve);
                penObj.setPenPoints(m_livePenPoints);
                m_undoStack.push(new AddGraphicObjectCommand(&m_document, penObj));
            }
            m_livePenPoints.clear();
        } else if (m_currentTool == CanvasTool::DrawingTool || m_currentTool == CanvasTool::ShapeRectangle) {
            QRectF r = QRectF(m_dragStartScenePos, sPos).normalized();
            if (r.width() > 5 && r.height() > 5) {
                GraphicObject sObj(0, GraphicObjectType::Shape);
                sObj.setPosition(r.topLeft());
                sObj.setRect(QRectF(0, 0, r.width(), r.height()));
                sObj.setShapeType(ShapeType::Rectangle);
                sObj.setStrokeWidth(1.5);
                sObj.setColor(Qt::black);
                m_undoStack.push(new AddGraphicObjectCommand(&m_document, sObj));
            }
        } else if (m_currentTool == CanvasTool::ShapeEllipse) {
            QRectF r = QRectF(m_dragStartScenePos, sPos).normalized();
            if (r.width() > 5 && r.height() > 5) {
                GraphicObject sObj(0, GraphicObjectType::Shape);
                sObj.setPosition(r.topLeft());
                sObj.setRect(QRectF(0, 0, r.width(), r.height()));
                sObj.setShapeType(ShapeType::Ellipse);
                sObj.setStrokeWidth(1.5);
                sObj.setColor(Qt::black);
                m_undoStack.push(new AddGraphicObjectCommand(&m_document, sObj));
            }
        }

        if (m_isPerspectiveDragging) {
            m_isPerspectiveDragging = false;
        }

        emit selectionBoundsChanged(selectionBoundingRect());
    }
    viewport()->update();
}

void ChemCanvas::mouseDoubleClickEvent(QMouseEvent *event) {
    QPointF sPos = mapToScene(event->pos());

    // 1. Double click on bond with Alt or direct double click on bond: open Bond Properties (Image 5)
    uint64_t hitB = hitTestBond(sPos);
    if (hitB != 0 && (event->modifiers() & Qt::AltModifier)) {
        openBondPropertiesDialog(hitB);
        return;
    }

    // 2. Double click on atom or bond: open inline editor or select entire molecule
    uint64_t hitA = hitTestAtom(sPos);
    if (hitA != 0) {
        if (m_currentTool == CanvasTool::TextAnnotation) {
            openInlineLabelEditor(hitA);
            return;
        }
        if (m_currentTool == CanvasTool::SelectMarquee || m_currentTool == CanvasTool::SelectLasso) {
            if (m_selectedAtomIds.contains(hitA)) {
                openInlineLabelEditor(hitA);
                return;
            } else {
                selectMoleculeAt(hitA);
                return;
            }
        } else {
            openInlineLabelEditor(hitA);
            return;
        }
    }

    if (hitB != 0) {
        selectMoleculeAt(hitB);
        return;
    }

    // 3. Double click on custom pivot: reset pivot to center
    if (m_hasCustomPivot) {
        if (std::hypot(sPos.x() - m_pivotPoint.x(), sPos.y() - m_pivotPoint.y()) <= 10.0) {
            resetPivotPoint();
            return;
        }
    }

    // 4. Double click in polygonal lasso: close polygon and select
    if (m_isPolygonLassoActive && m_polygonLassoPoints.size() >= 3) {
        selectObjectsInPolygon(m_polygonLassoPoints, event->modifiers() & Qt::ShiftModifier);
        m_polygonLassoPoints.clear();
        m_isPolygonLassoActive = false;
        viewport()->update();
        return;
    }

    // 5. Double click on text graphic: text edit
    uint64_t hitG = hitTestGraphic(sPos);
    if (hitG != 0) {
        GraphicObject *g = m_document.graphicObject(hitG);
        if (g && g->type() == GraphicObjectType::Text) {
            openInlineGraphicTextEditor(hitG);
        }
    }
}

void ChemCanvas::contextMenuEvent(QContextMenuEvent *event) {
    QPointF sPos = mapToScene(event->pos());
    uint64_t hitA = hitTestAtom(sPos);
    uint64_t hitB = hitTestBond(sPos);
    uint64_t hitG = hitTestGraphic(sPos);
    uint64_t hitReactionId = 0;
    double nearestReactionDistance = 12.0;
    for (const Reaction &reaction : m_document.reactions()) {
        const ReactionArrow arrow = reaction.arrow();
        const QPointF segment = arrow.end() - arrow.start();
        const double segmentLengthSquared = QPointF::dotProduct(segment, segment);
        const double projection = segmentLengthSquared > 0.0
                                      ? std::clamp(QPointF::dotProduct(sPos - arrow.start(), segment) /
                                                       segmentLengthSquared,
                                                   0.0, 1.0)
                                      : 0.0;
        const QPointF nearestPoint = arrow.start() + segment * projection;
        const double distance = QLineF(sPos, nearestPoint).length();
        if (distance < nearestReactionDistance) {
            nearestReactionDistance = distance;
            hitReactionId = reaction.id();
        }
    }

    if (hitG != 0 && !m_selectedGraphicIds.contains(hitG)) {
        selectGraphic(hitG);
    } else if (hitB != 0 && !m_selectedBondIds.contains(hitB)) {
        m_selectedBondIds.clear();
        m_selectedAtomIds.clear();
        m_selectedGraphicIds.clear();
        m_selectedBondIds.append(hitB);
        viewport()->update();
    } else if (hitA != 0 && !m_selectedAtomIds.contains(hitA)) {
        m_selectedBondIds.clear();
        m_selectedAtomIds.clear();
        m_selectedGraphicIds.clear();
        m_selectedAtomIds.append(hitA);
        viewport()->update();
    }

    QMenu menu(this);

    if (hitReactionId != 0) {
        menu.addAction("Edit Reaction Conditions…", this, [this, hitReactionId] {
            const Reaction *reaction = m_document.reaction(hitReactionId);
            if (!reaction) return;
            const ReactionArrow arrow = reaction->arrow();
            QDialog dialog(this);
            dialog.setWindowTitle("Reaction Conditions");
            auto *layout = new QFormLayout(&dialog);
            auto *aboveEdit = new QLineEdit(arrow.conditionsAbove(), &dialog);
            auto *belowEdit = new QLineEdit(arrow.conditionsBelow(), &dialog);
            aboveEdit->setPlaceholderText("e.g. catalyst, temperature, solvent");
            belowEdit->setPlaceholderText("e.g. pressure, time, additional conditions");
            layout->addRow("Above arrow:", aboveEdit);
            layout->addRow("Below arrow:", belowEdit);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
            layout->addRow(buttons);
            connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            if (dialog.exec() != QDialog::Accepted) return;
            if (aboveEdit->text() == arrow.conditionsAbove() &&
                belowEdit->text() == arrow.conditionsBelow()) return;
            m_undoStack.push(new ChangeReactionConditionsCommand(
                &m_document, hitReactionId, aboveEdit->text(), belowEdit->text()));
            emit documentModified();
            viewport()->update();
        });
        menu.addSeparator();
    }

    if (!m_selectedGraphicIds.isEmpty()) {
        const uint64_t graphicId = m_selectedGraphicIds.first();
        const GraphicObject *object = m_document.graphicObject(graphicId);
        if (object && object->type() == GraphicObjectType::Text) {
            menu.addAction("Edit Text…", this, [this, graphicId] {
                openInlineGraphicTextEditor(graphicId);
            });
            auto *formatMenu = menu.addMenu("Text Formatting");
            auto *boldAction = formatMenu->addAction("Bold");
            boldAction->setCheckable(true);
            boldAction->setChecked(object->isBold());
            connect(boldAction, &QAction::triggered, this, [this, boldAction] {
                setSelectedTextBold(boldAction->isChecked());
            });
            auto *italicAction = formatMenu->addAction("Italic");
            italicAction->setCheckable(true);
            italicAction->setChecked(object->isItalic());
            connect(italicAction, &QAction::triggered, this, [this, italicAction] {
                setSelectedTextItalic(italicAction->isChecked());
            });
            auto *underlineAction = formatMenu->addAction("Underline");
            underlineAction->setCheckable(true);
            underlineAction->setChecked(object->isUnderline());
            connect(underlineAction, &QAction::triggered, this, [this, underlineAction] {
                setSelectedTextUnderline(underlineAction->isChecked());
            });
            formatMenu->addAction("Font Size…", this, [this] {
                bool accepted = false;
                const int size = QInputDialog::getInt(this, "Text Size", "Point size:",
                                                       12, 1, 512, 1, &accepted);
                if (accepted) setSelectedTextFontSize(size);
            });
            menu.addSeparator();
        } else {
            menu.addAction("Set Outline Color…", this, [this] {
                const QColor color = QColorDialog::getColor(Qt::black, this, "Select Graphic Color");
                if (color.isValid()) paintSelectedColor(color);
            });
            if (object && object->type() == GraphicObjectType::Shape) {
                const QColor currentFill = object->fillColor().isValid()
                    ? object->fillColor() : QColor(Qt::transparent);
                menu.addAction("Set Fill Color…", this, [this, currentFill] {
                    const QColor color = QColorDialog::getColor(
                        currentFill, this, "Select Shape Fill", QColorDialog::ShowAlphaChannel);
                    if (color.isValid()) setSelectedShapeFillColor(color);
                });
                menu.addAction("Line Width…", this, [this, object] {
                    bool accepted = false;
                    const double width = QInputDialog::getDouble(
                        this, "Shape Line Width", "Width:", object->strokeWidth(), 0.1, 100.0, 1, &accepted);
                    if (accepted) setSelectedShapeStrokeWidth(width);
                });
            }
            menu.addSeparator();
        }
    }

    if (!m_selectedAtomIds.isEmpty()) {
        uint64_t targetAtom = m_selectedAtomIds.first();
        Atom *at = m_document.findAtom(targetAtom);
        menu.addAction("Edit Atom Label… (Return / T)", this, [this, targetAtom]{ openInlineLabelEditor(targetAtom); });
        menu.addAction("Set Atom Map Number…", this, [this, targetAtom] {
            const Atom *atom = m_document.findAtom(targetAtom);
            if (!atom) return;
            bool accepted = false;
            const int mapNumber = QInputDialog::getInt(
                this, "Atom Map Number", "Map number (0 clears mapping):",
                atom->atomMap(), 0, 99999, 1, &accepted);
            if (!accepted || mapNumber == atom->atomMap()) return;
            m_undoStack.push(new ChangeAtomMapCommand(&m_document, targetAtom, mapNumber));
            emit documentModified();
            rebuildScene();
        });
        menu.addAction("Set Stoichiometric Coefficient…", this, [this, targetAtom] {
            uint64_t moleculeId = 0;
            if (!m_document.findAtom(targetAtom, &moleculeId)) return;
            const Molecule *molecule = m_document.molecule(moleculeId);
            if (!molecule) return;
            bool accepted = false;
            const int coefficient = QInputDialog::getInt(
                this, "Stoichiometric Coefficient", "Coefficient:",
                molecule->stoichiometricCoefficient(), 1, 999, 1, &accepted);
            if (!accepted || coefficient == molecule->stoichiometricCoefficient()) return;
            m_undoStack.push(new ChangeMoleculeCoefficientCommand(
                &m_document, moleculeId, coefficient));
            emit documentModified();
            viewport()->update();
        });
        menu.addAction("Atom Properties…", this, [this, targetAtom] {
            const Atom *atom = m_document.findAtom(targetAtom);
            if (!atom) return;

            QDialog dialog(this);
            dialog.setWindowTitle(QString("%1 Atom Properties").arg(atom->displayLabel()));
            auto *layout = new QFormLayout(&dialog);

            auto *isotopeSpin = new QSpinBox(&dialog);
            isotopeSpin->setRange(0, 300);
            isotopeSpin->setSpecialValueText("Natural abundance");
            isotopeSpin->setValue(atom->isotope());
            layout->addRow("Isotope mass:", isotopeSpin);

            auto *chargeSpin = new QSpinBox(&dialog);
            chargeSpin->setRange(-8, 8);
            chargeSpin->setValue(atom->formalCharge());
            layout->addRow("Formal charge:", chargeSpin);

            auto *radicalCombo = new QComboBox(&dialog);
            radicalCombo->addItem("None", static_cast<int>(RadicalType::None));
            radicalCombo->addItem("One unpaired electron", static_cast<int>(RadicalType::Monoradical));
            radicalCombo->addItem("Two unpaired electrons (triplet)", static_cast<int>(RadicalType::DiradicalTriplet));
            radicalCombo->addItem("Two unpaired electrons (singlet)", static_cast<int>(RadicalType::DiradicalSinglet));
            radicalCombo->setCurrentIndex(radicalCombo->findData(static_cast<int>(atom->radical())));
            layout->addRow("Radical:", radicalCombo);

            auto *lonePairsSpin = new QSpinBox(&dialog);
            lonePairsSpin->setRange(0, 8);
            lonePairsSpin->setValue(atom->lonePairs());
            layout->addRow("Lone pairs:", lonePairsSpin);

            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
            layout->addRow(buttons);
            connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            if (dialog.exec() != QDialog::Accepted) return;

            const auto radical = static_cast<RadicalType>(radicalCombo->currentData().toInt());
            m_undoStack.push(new ChangeAtomPropertiesCommand(
                &m_document, targetAtom, isotopeSpin->value(), chargeSpin->value(),
                radical, lonePairsSpin->value()));
            emit documentModified();
            rebuildScene();
        });
        if (at && ChemicalAbbreviationManager::instance().canExpand(at->displayLabel())) {
            menu.addAction(QString("Expand Abbreviation (%1)").arg(at->displayLabel()), this, [this, targetAtom]{
                expandAbbreviation(targetAtom);
            });
        }
        menu.addSeparator();
    }

    if (!m_selectedBondIds.isEmpty()) {
        uint64_t targetBond = m_selectedBondIds.first();
        menu.addAction("Edit Selected Bonds…", this, [this, targetBond]{ openBondPropertiesDialog(targetBond); });
        menu.addSeparator();

        auto *typeMenu = menu.addMenu("Bond Type");
        typeMenu->addAction("Solid Single", this, [this]{ setSelectedBondStyle(BondStyle::Plain); });
        typeMenu->addAction("Double", this, [this]{
            for (uint64_t bId : m_selectedBondIds) {
                if (auto *b = m_document.findBond(bId)) { b->setOrder(BondOrder::Double); b->setStyle(BondStyle::Plain); }
            }
            rebuildScene();
        });
        typeMenu->addAction("Triple", this, [this]{
            for (uint64_t bId : m_selectedBondIds) {
                if (auto *b = m_document.findBond(bId)) { b->setOrder(BondOrder::Triple); b->setStyle(BondStyle::Plain); }
            }
            rebuildScene();
        });
        typeMenu->addAction("Wedge (Up)", this, [this]{ setSelectedBondStyle(BondStyle::Wedge); });
        typeMenu->addAction("Hashed Wedge (Down)", this, [this]{ setSelectedBondStyle(BondStyle::HashedWedge); });
        typeMenu->addAction("Dashed", this, [this]{ setSelectedBondStyle(BondStyle::Dashed); });
        typeMenu->addAction("Wavy", this, [this]{ setSelectedBondStyle(BondStyle::Wavy); });
        typeMenu->addAction("Dative Arrow", this, [this]{ setSelectedBondStyle(BondStyle::DativeArrow); });
    }

    // Highlight Submenu (Image 3)
    auto *hlMenu = menu.addMenu("Highlight");
    QList<QPair<QString, QColor>> hlColors = {
        {"Red", QColor(0xe5, 0x39, 0x35)},
        {"Orange", QColor(0xfb, 0x8c, 0x00)},
        {"Yellow", QColor(0xfd, 0xd8, 0x35)},
        {"Green", QColor(0x43, 0xa0, 0x47)},
        {"Cyan", QColor(0x00, 0xac, 0xc1)},
        {"Blue", QColor(0x1e, 0x88, 0xe5)},
        {"Purple", QColor(0x8e, 0x24, 0xaa)},
        {"Pink", QColor(0xd8, 0x1b, 0x60)}
    };
    for (const auto &pair : hlColors) {
        hlMenu->addAction(pair.first, this, [this, pair]{ highlightSelected(pair.second); });
    }
    hlMenu->addSeparator();
    hlMenu->addAction("No Highlight", this, &ChemCanvas::clearHighlightSelected);

    menu.addSeparator();
    menu.addAction("Clean Up Structure (Cmd+K)", this, &ChemCanvas::cleanUpStructure);
    menu.addAction("Check Structure for Issues…", this, &ChemCanvas::checkStructureQuality);
    menu.addSeparator();
    menu.addAction("Duplicate (Cmd+D)", this, &ChemCanvas::duplicateSelection);
    menu.addAction("Copy (Cmd+C)", this, &ChemCanvas::copySelection);
    menu.addAction("Cut (Cmd+X)", this, &ChemCanvas::cutSelection);
    menu.addAction("Delete", this, &ChemCanvas::deleteSelection);

    menu.exec(event->globalPos());
}

void ChemCanvas::wheelEvent(QWheelEvent *event) {
    if (event->modifiers() & Qt::ControlModifier) {
        setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
        double factor = (event->angleDelta().y() > 0) ? 1.15 : (1.0 / 1.15);
        setZoomLevel(m_zoomLevel * factor);
        setTransformationAnchor(QGraphicsView::AnchorViewCenter);
        event->accept();
    } else {
        QGraphicsView::wheelEvent(event);
    }
}

bool ChemCanvas::viewportEvent(QEvent *event) {
    switch (event->type()) {
    case QEvent::DragEnter:
        dragEnterEvent(static_cast<QDragEnterEvent *>(event));
        return event->isAccepted();
    case QEvent::DragMove:
        dragMoveEvent(static_cast<QDragMoveEvent *>(event));
        return event->isAccepted();
    case QEvent::Drop:
        dropEvent(static_cast<QDropEvent *>(event));
        return event->isAccepted();
    default:
        break;
    }
    return QGraphicsView::viewportEvent(event);
}

void ChemCanvas::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasFormat("application/x-molforge-structure") ||
        event->mimeData()->hasText() ||
        event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void ChemCanvas::dragMoveEvent(QDragMoveEvent *event) {
    if (event->mimeData()->hasFormat("application/x-molforge-structure") ||
        event->mimeData()->hasText() ||
        event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void ChemCanvas::dropEvent(QDropEvent *event) {
    if (handleDrop(event->position().toPoint(), event->mimeData())) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

bool ChemCanvas::handleDrop(const QPoint &dropViewPos, const QMimeData *mimeData) {
    if (!mimeData) return false;
    QPointF dropScenePos = mapToScene(dropViewPos);

    Molecule mol;
    QString structureSource;

    if (mimeData->hasFormat("application/x-molforge-structure")) {
        QByteArray data = mimeData->data("application/x-molforge-structure");
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isNull() && doc.isObject()) {
            QString smi = doc.object().value("smiles").toString();
            if (!smi.isEmpty()) {
                mol = ChemistryEngine::instance().fromSMILES(smi);
                structureSource = doc.object().value("name").toString();
            }
        } else {
            QString smi = QString::fromUtf8(data).trimmed();
            mol = ChemistryEngine::instance().fromSMILES(smi);
            structureSource = smi;
        }
    } else if (mimeData->hasUrls()) {
        for (const QUrl &url : mimeData->urls()) {
            if (url.isLocalFile()) {
                QString path = url.toLocalFile();
                if (path.endsWith(".mol", Qt::CaseInsensitive) || path.endsWith(".sdf", Qt::CaseInsensitive)) {
                    mol = MolFileWriter::readMolFile(path);
                    structureSource = QFileInfo(path).baseName();
                    break;
                } else if (path.endsWith(".smi", Qt::CaseInsensitive)) {
                    QFile file(path);
                    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                        QString line = QString::fromUtf8(file.readLine()).trimmed();
                        mol = ChemistryEngine::instance().fromSMILES(line);
                        structureSource = QFileInfo(path).baseName();
                        break;
                    }
                }
            }
        }
    } else if (mimeData->hasText()) {
        QString text = mimeData->text().trimmed();
        if (text.contains("M  END") || text.contains("V2000") || text.contains("V3000")) {
            mol = MolFileWriter::readMolString(text);
            structureSource = "MolBlock";
        } else {
            mol = ChemistryEngine::instance().fromSMILES(text);
            if (mol.isEmpty() || mol.atoms().isEmpty()) {
                QString err;
                IupacNaming::nameToStructure(text, mol, err);
            }
            structureSource = text;
        }
    }

    if (!mol.isEmpty() && !mol.atoms().isEmpty()) {
        // Center the structure centroid exactly at dropScenePos
        QRectF b = mol.boundingRect();
        QPointF center = b.center();
        QPointF delta = dropScenePos - center;
        mol.translate(delta);

        auto *cmd = new AddMoleculeCommand(&m_document, mol);
        cmd->setText(QString("Drop Structure %1").arg(structureSource));
        m_undoStack.push(cmd);

        uint64_t addedMolId = cmd->moleculeId();
        const Molecule *addedMol = m_document.molecule(addedMolId);

        // Select the newly dropped molecule
        clearSelection();
        if (addedMol) {
            for (const auto &at : addedMol->atoms()) {
                m_selectedAtomIds.append(at.id());
            }
            for (const auto &bnd : addedMol->bonds()) {
                m_selectedBondIds.append(bnd.id());
            }
            ensureSceneEncompasses(addedMol->boundingRect());
        }

        ensureSceneEncompasses(mol.boundingRect());
        emit documentModified();
        emit selectionChanged(m_selectedAtomIds, m_selectedBondIds);
        emit selectionBoundsChanged(selectionBoundingRect());
        rebuildScene();
        viewport()->update();

        emit statusMessage(QString("Dropped chemical structure at (%1, %2)").arg(dropScenePos.x(), 0, 'f', 1).arg(dropScenePos.y(), 0, 'f', 1));
        return true;
    }
    return false;
}

void ChemCanvas::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        m_spaceBarPressed = true;
        setCursor(Qt::OpenHandCursor);
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        if (m_isPolygonLassoActive) {
            m_isPolygonLassoActive = false;
            m_polygonLassoPoints.clear();
            viewport()->update();
            return;
        }
        clearSelection();
        return;
    }
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
        deleteSelection();
        return;
    }
    if (event->matches(QKeySequence::SelectAll)) {
        selectAll();
        return;
    }
    if (event->matches(QKeySequence::Copy)) {
        copySelection();
        return;
    }
    if (event->matches(QKeySequence::Cut)) {
        cutSelection();
        return;
    }
    if (event->matches(QKeySequence::Paste)) {
        paste();
        return;
    }
    if (event->modifiers() & Qt::ControlModifier && event->key() == Qt::Key_D) {
        duplicateSelection();
        return;
    }
    if (event->key() == Qt::Key_Z && (event->modifiers() & Qt::ControlModifier)) {
        if (event->modifiers() & Qt::ShiftModifier) m_undoStack.redo();
        else m_undoStack.undo();
        viewport()->update();
        return;
    }

    // Selected atom inline label editing (Return / Enter / T)
    if (m_selectedAtomIds.size() == 1 && !(event->modifiers() & Qt::ControlModifier)) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_T) {
            openInlineLabelEditor(m_selectedAtomIds.first());
            return;
        }
    }

    // ChemDraw Hotkey Engine
    // 1. Hovering on Atom Hotspot
    if (m_hoveredAtomId != 0 && !(event->modifiers() & Qt::ControlModifier)) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_T) {
            openInlineLabelEditor(m_hoveredAtomId);
            return;
        }
        uint64_t molId = 0;
        Atom *at = m_document.findAtom(m_hoveredAtomId, &molId);
        Molecule *mol = m_document.molecule(molId);
        QString keyText = event->text();
        int key = event->key();

        if (at && mol) {
            auto getSproutAngle = [&]() -> double {
                auto bonds = mol->connectedBonds(at->id());
                if (bonds.isEmpty()) return 0.0;
                if (bonds.size() == 1) {
                    const Bond *b = mol->bond(bonds.first());
                    if (b) {
                        uint64_t otherId = (b->atom1Id() == at->id()) ? b->atom2Id() : b->atom1Id();
                        const Atom *otherAt = mol->atom(otherId);
                        if (otherAt) {
                            QPointF diff = at->position() - otherAt->position();
                            double baseAngle = std::atan2(diff.y(), diff.x());
                            return baseAngle + (at->position().y() < otherAt->position().y() ? -M_PI / 3.0 : M_PI / 3.0);
                        }
                    }
                }
                QList<double> angles;
                for (uint64_t bId : bonds) {
                    const Bond *b = mol->bond(bId);
                    if (b) {
                        uint64_t otherId = (b->atom1Id() == at->id()) ? b->atom2Id() : b->atom1Id();
                        const Atom *otherAt = mol->atom(otherId);
                        if (otherAt) {
                            QPointF d = otherAt->position() - at->position();
                            angles.append(std::atan2(d.y(), d.x()));
                        }
                    }
                }
                std::sort(angles.begin(), angles.end());
                double maxGap = 0;
                double bisector = 0;
                for (int i = 0; i < angles.size(); ++i) {
                    double a1 = angles[i];
                    double a2 = (i + 1 < angles.size()) ? angles[i + 1] : (angles[0] + 2.0 * M_PI);
                    double gap = a2 - a1;
                    if (gap > maxGap) {
                        maxGap = gap;
                        bisector = a1 + gap / 2.0;
                    }
                }
                return bisector;
            };

            double stdLen = m_document.style().standardBondLength;

            if (key == Qt::Key_1 || key == Qt::Key_0) {
                // Sprout methyl single bond
                double ang = getSproutAngle();
                QPointF newP = at->position() + QPointF(std::cos(ang) * stdLen, std::sin(ang) * stdLen);
                m_undoStack.beginMacro("Sprout Single Bond");
                auto *aCmd = new AddAtomCommand(&m_document, molId, Atom(0, "C", newP));
                m_undoStack.push(aCmd);
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, at->id(), aCmd->atomId(), BondOrder::Single)));
                m_undoStack.endMacro();
                viewport()->update();
                return;
            } else if (key == Qt::Key_2) {
                // Sprout carbonyl (=O)
                double ang = getSproutAngle();
                QPointF newP = at->position() + QPointF(std::cos(ang) * stdLen, std::sin(ang) * stdLen);
                m_undoStack.beginMacro("Sprout Carbonyl Bond");
                auto *aCmd = new AddAtomCommand(&m_document, molId, Atom(0, "O", newP));
                m_undoStack.push(aCmd);
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, at->id(), aCmd->atomId(), BondOrder::Double)));
                m_undoStack.endMacro();
                viewport()->update();
                return;
            } else if (key == Qt::Key_3 || keyText.toLower() == "a") {
                // Sprout phenyl ring
                double ang = getSproutAngle();
                QPointF center = at->position() + QPointF(std::cos(ang) * stdLen * 1.732, std::sin(ang) * stdLen * 1.732);
                handleRingStamp(center, 6, true);
                return;
            } else if (key == Qt::Key_4) {
                double ang = getSproutAngle();
                handleRingStamp(at->position() + QPointF(std::cos(ang) * stdLen, std::sin(ang) * stdLen), 4, false);
                return;
            } else if (key == Qt::Key_5) {
                double ang = getSproutAngle();
                handleRingStamp(at->position() + QPointF(std::cos(ang) * stdLen, std::sin(ang) * stdLen), 5, false);
                return;
            } else if (key == Qt::Key_6) {
                double ang = getSproutAngle();
                handleRingStamp(at->position() + QPointF(std::cos(ang) * stdLen, std::sin(ang) * stdLen), 6, false);
                return;
            } else if (key == Qt::Key_8) {
                // Methylidene (=CH2)
                double ang = getSproutAngle();
                QPointF newP = at->position() + QPointF(std::cos(ang) * stdLen, std::sin(ang) * stdLen);
                m_undoStack.beginMacro("Sprout Methylidene Bond");
                auto *aCmd = new AddAtomCommand(&m_document, molId, Atom(0, "C", newP));
                m_undoStack.push(aCmd);
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, at->id(), aCmd->atomId(), BondOrder::Double)));
                m_undoStack.endMacro();
                viewport()->update();
                return;
            } else if (key == Qt::Key_9) {
                // gem-dimethyl
                double ang = getSproutAngle();
                QPointF p1 = at->position() + QPointF(std::cos(ang - M_PI / 6.0) * stdLen, std::sin(ang - M_PI / 6.0) * stdLen);
                QPointF p2 = at->position() + QPointF(std::cos(ang + M_PI / 6.0) * stdLen, std::sin(ang + M_PI / 6.0) * stdLen);
                m_undoStack.beginMacro("Sprout Gem-Dimethyl");
                auto *aCmd1 = new AddAtomCommand(&m_document, molId, Atom(0, "C", p1));
                m_undoStack.push(aCmd1);
                auto *aCmd2 = new AddAtomCommand(&m_document, molId, Atom(0, "C", p2));
                m_undoStack.push(aCmd2);
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, at->id(), aCmd1->atomId(), BondOrder::Single)));
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, at->id(), aCmd2->atomId(), BondOrder::Single)));
                m_undoStack.endMacro();
                viewport()->update();
                return;
            } else if (keyText == "+" || key == Qt::Key_Plus) {
                m_undoStack.push(new ChangeAtomChargeOrRadicalCommand(&m_document, m_hoveredAtomId, at->formalCharge() + 1, at->radical()));
                viewport()->update();
                return;
            } else if (keyText == "-" || key == Qt::Key_Minus) {
                m_undoStack.push(new ChangeAtomChargeOrRadicalCommand(&m_document, m_hoveredAtomId, at->formalCharge() - 1, at->radical()));
                viewport()->update();
                return;
            } else if (keyText == "." || key == Qt::Key_Period) {
                RadicalType nextRad = (at->radical() == RadicalType::None) ? RadicalType::Monoradical : RadicalType::None;
                m_undoStack.push(new ChangeAtomChargeOrRadicalCommand(&m_document, m_hoveredAtomId, at->formalCharge(), nextRad));
                viewport()->update();
                return;
            } else if (keyText == ":" || key == Qt::Key_Colon || (event->modifiers() & Qt::ShiftModifier && key == Qt::Key_Semicolon)) {
                RadicalType nextRad = (at->radical() == RadicalType::DiradicalTriplet) ? RadicalType::None : RadicalType::DiradicalTriplet;
                m_undoStack.push(new ChangeAtomChargeOrRadicalCommand(&m_document, m_hoveredAtomId, at->formalCharge(), nextRad));
                viewport()->update();
                return;
            } else {
                QString sym;
                bool isShift = (event->modifiers() & Qt::ShiftModifier);
                if (isShift && (keyText == "O" || key == Qt::Key_O)) sym = "OMe";
                else if (!isShift && (keyText == "o" || keyText == "q" || key == Qt::Key_O || key == Qt::Key_Q)) sym = "O";
                else if (isShift && (keyText == "N" || key == Qt::Key_N)) sym = "NO2";
                else if (!isShift && (keyText == "n" || key == Qt::Key_N)) sym = "N";
                else if (isShift && (keyText == "P" || key == Qt::Key_P)) sym = "Ph";
                else if (!isShift && (keyText == "p" || key == Qt::Key_P)) sym = "P";
                else if (isShift && (keyText == "F" || key == Qt::Key_F)) sym = "CF3";
                else if (!isShift && (keyText == "f" || key == Qt::Key_F)) sym = "F";
                else if (keyText == "l" || keyText == "L" || key == Qt::Key_L) sym = "Cl";
                else if (keyText == "b" || keyText == "B" || key == Qt::Key_B) sym = "Br";
                else if (keyText == "i" || keyText == "I" || key == Qt::Key_I) sym = "I";
                else if (keyText == "h" || keyText == "H" || key == Qt::Key_H) sym = "H";
                else if (keyText == "c" || key == Qt::Key_C) sym = "C";
                else if (keyText == "s" || key == Qt::Key_S) sym = "S";
                else if (keyText == "m" || key == Qt::Key_M) sym = "Me";
                else if (keyText == "e" || key == Qt::Key_E) sym = "Et";
                else if (PeriodicTable::instance().isValidElement(keyText.toUpper())) sym = keyText.toUpper();

                if (!sym.isEmpty()) {
                    m_undoStack.push(new ChangeAtomLabelCommand(&m_document, m_hoveredAtomId, sym));
                    viewport()->update();
                    return;
                }
            }
        }
    }

    // 2. Hovering on Bond Hotspot
    if (m_hoveredBondId != 0 && !(event->modifiers() & Qt::ControlModifier)) {
        Bond *b = m_document.findBond(m_hoveredBondId);
        if (b) {
            QString keyText = event->text();
            int key = event->key();

            BondOrder newOrder = b->order();
            BondStyle newStyle = b->style();

            if (key == Qt::Key_1) { newOrder = BondOrder::Single; newStyle = BondStyle::Plain; }
            else if (key == Qt::Key_2) { newOrder = BondOrder::Double; newStyle = BondStyle::Plain; }
            else if (key == Qt::Key_3) { newOrder = BondOrder::Triple; newStyle = BondStyle::Plain; }
            else if (key == Qt::Key_4) { newOrder = BondOrder::Quadruple; newStyle = BondStyle::Plain; }
            else if (key == Qt::Key_0) { newOrder = BondOrder::Dative; newStyle = BondStyle::DativeArrow; }
            else if (keyText == "w" || key == Qt::Key_W) { newOrder = BondOrder::Single; newStyle = BondStyle::Wedge; }
            else if (keyText == "h" || (key == Qt::Key_H && !(event->modifiers() & Qt::ShiftModifier))) { newOrder = BondOrder::Single; newStyle = BondStyle::HashedWedge; }
            else if (keyText == "H" || (key == Qt::Key_H && (event->modifiers() & Qt::ShiftModifier))) { newOrder = BondOrder::Single; newStyle = BondStyle::Hashed; }
            else if (keyText == "d" || key == Qt::Key_D) { newOrder = BondOrder::Single; newStyle = BondStyle::Dashed; }
            else if (keyText == "y" || key == Qt::Key_Y) { newOrder = BondOrder::Single; newStyle = BondStyle::Wavy; }
            else if (keyText == "b" || key == Qt::Key_B) { newOrder = BondOrder::Single; newStyle = BondStyle::Bold; }

            if (newOrder != b->order() || newStyle != b->style()) {
                m_undoStack.push(new ChangeBondOrderCommand(&m_document, m_hoveredBondId, newOrder, newStyle));
                viewport()->update();
                return;
            }
        }
    }

    // 3. Generic Hotkeys (When cursor is not over any hotspot)
    if (m_hoveredAtomId == 0 && m_hoveredBondId == 0 && !(event->modifiers() & Qt::ControlModifier)) {
        int key = event->key();
        QString text = event->text();

        if (key == Qt::Key_Space) {
            if (m_currentTool == CanvasTool::SelectMarquee || m_currentTool == CanvasTool::SelectLasso) {
                setTool(m_lastDrawingTool);
            } else {
                setTool(CanvasTool::SelectMarquee);
            }
            return;
        } else if (text == "x") {
            setTool(CanvasTool::BondSingle);
            return;
        } else if (text == "X") {
            setTool(CanvasTool::AcyclicChain);
            return;
        } else if (text == "t") {
            setTool(CanvasTool::TextAnnotation);
            return;
        } else if (text == "T") {
            setTool(CanvasTool::BracketPolymer);
            return;
        } else if (text == "e") {
            setTool(CanvasTool::ReactionArrowForward);
            return;
        } else if (text == "E") {
            setTool(CanvasTool::ChemicalSymbols);
            return;
        } else if (text == "j") {
            setTool(CanvasTool::RingBenzene);
            return;
        } else if (text == "J") {
            setTool(CanvasTool::RingCyclopentadiene);
            return;
        } else if (text == "g") {
            setTool(CanvasTool::TLCPlate);
            return;
        } else if (text == "G") {
            setTool(CanvasTool::OrbitalTool);
            return;
        }
    }

    QGraphicsView::keyPressEvent(event);
}

void ChemCanvas::keyReleaseEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        m_spaceBarPressed = false;
        if (!m_isPanning) setCursor(Qt::ArrowCursor);
        return;
    }
    QGraphicsView::keyReleaseEvent(event);
}

void ChemCanvas::handleAtomToolClick(const QPointF &pos) {
    uint64_t hitA = hitTestAtom(pos);
    if (hitA != 0) {
        Atom *at = m_document.findAtom(hitA);
        if (at) {
            m_undoStack.push(new ChangeAtomElementCommand(&m_document, hitA, m_activeElement));
        }
    } else {
        Atom newAt(0, m_activeElement, pos);
        uint64_t targetMolId = 1;
        if (!m_document.molecules().isEmpty()) {
            targetMolId = m_document.molecules().first().id();
        }
        m_undoStack.push(new AddAtomCommand(&m_document, targetMolId, newAt));
    }
}

void ChemCanvas::handleBondCreation(uint64_t startAtomId, const QPointF &endPos, BondOrder order, BondStyle style, uint64_t startMolId) {
    uint64_t targetMolId = 1;
    if (!m_document.molecules().isEmpty()) {
        targetMolId = m_document.molecules().first().id();
    }

    if (startAtomId == 0) {
        uint64_t hitEndMolId = 0;
        uint64_t hitEndAtomId = hitTestAtom(endPos, 12.0, &hitEndMolId);
        if (hitEndAtomId != 0) {
            // Dragged from empty space into an existing atom: connect/sprout towards existing atom
            Atom *aEnd = m_document.findAtom(hitEndAtomId, &hitEndMolId);
            if (aEnd) {
                QPointF snappedStart = snapPoint(m_dragStartScenePos, aEnd->position(), true);
                double stdLen = m_document.style().standardBondLength;
                QPointF v = snappedStart - aEnd->position();
                double d = std::hypot(v.x(), v.y());
                if (d > 0.1) snappedStart = aEnd->position() + (v / d) * stdLen;

                Atom newAt(0, "C", snappedStart);
                Molecule *m = m_document.molecule(hitEndMolId);
                if (m) {
                    m_undoStack.beginMacro("Add Bond");
                    auto *cmdAtom = new AddAtomCommand(&m_document, hitEndMolId, newAt);
                    m_undoStack.push(cmdAtom);
                    uint64_t newAId = cmdAtom->atomId();
                    m_undoStack.push(new AddBondCommand(&m_document, hitEndMolId, Bond(0, newAId, hitEndAtomId, order, style)));
                    m_undoStack.endMacro();
                    emit documentModified();
                    rebuildScene();
                    return;
                }
            }
        }

        // Created bond from empty space -> create 2 atoms and 1 bond
        QPointF snappedEnd = snapPoint(endPos, m_dragStartScenePos, true);
        if (std::hypot(snappedEnd.x() - m_dragStartScenePos.x(), snappedEnd.y() - m_dragStartScenePos.y()) < 5.0) {
            // Just a click in empty space -> create a single atom
            Atom at(0, m_activeElement.isEmpty() ? "C" : m_activeElement, m_dragStartScenePos);
            m_undoStack.push(new AddAtomCommand(&m_document, targetMolId, at));
            emit documentModified();
            rebuildScene();
            return;
        }

        Atom a1(0, "C", m_dragStartScenePos);
        Atom a2(0, "C", snappedEnd);
        Molecule newMol(0);
        uint64_t id1 = newMol.addAtom(a1);
        uint64_t id2 = newMol.addAtom(a2);
        newMol.addBond(Bond(0, id1, id2, order, style));
        m_undoStack.push(new AddMoleculeCommand(&m_document, newMol));
        emit documentModified();
        rebuildScene();
        return;
    }

    // Dragged from an existing atom
    uint64_t molId = startMolId;
    Atom *a1 = nullptr;
    if (molId != 0) {
        Molecule *m = m_document.molecule(molId);
        if (m) a1 = m->atom(startAtomId);
    }
    if (!a1) {
        a1 = m_document.findAtom(startAtomId, &molId);
    }
    if (!a1) return;

    uint64_t endMolId = 0;
    uint64_t endAtomId = hitTestAtom(endPos, 12.0, &endMolId);
    if (endAtomId != 0 && (endAtomId != startAtomId || endMolId != molId)) {
        // Connect existing atom to existing atom
        Atom *a2 = nullptr;
        if (endMolId != 0) {
            Molecule *m = m_document.molecule(endMolId);
            if (m) a2 = m->atom(endAtomId);
        }
        if (!a2) {
            a2 = m_document.findAtom(endAtomId, &endMolId);
        }
        if (!a2) return;

        if (molId == endMolId) {
            Molecule *m = m_document.molecule(molId);
            if (m) {
                if (m->findBondBetween(startAtomId, endAtomId)) return; // Already bonded
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, startAtomId, endAtomId, order, style)));
                emit documentModified();
                rebuildScene();
            }
        } else {
            // Drag between two DIFFERENT molecules -> MERGE them together with explicit endpoints!
            MergeEndpoint ep1(molId, startAtomId);
            MergeEndpoint ep2(endMolId, endAtomId);
            m_undoStack.push(new ConnectAndMergeMoleculesCommand(&m_document, ep1, ep2, order, style));
            emit documentModified();
            rebuildScene();
        }
    } else if (endAtomId == 0 && std::hypot(endPos.x() - a1->position().x(), endPos.y() - a1->position().y()) >= 5.0) {
        // Drag to empty space: snap to standard 30pt bond length and standard angles (120, 60, etc.)
        QPointF snapped = snapPoint(endPos, a1->position(), true);
        double stdLen = m_document.style().standardBondLength;
        QPointF v = snapped - a1->position();
        double d = std::hypot(v.x(), v.y());
        if (d > 0.1) {
            snapped = a1->position() + (v / d) * stdLen;
        }

        Atom newAt(0, "C", snapped);
        Molecule *m = m_document.molecule(molId);
        if (m) {
            m_undoStack.beginMacro("Add Bond");
            auto *cmdAtom = new AddAtomCommand(&m_document, molId, newAt);
            m_undoStack.push(cmdAtom);
            uint64_t newAId = cmdAtom->atomId();
            m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, startAtomId, newAId, order, style)));
            m_undoStack.endMacro();
            emit documentModified();
            rebuildScene();
        }
    } else {
        // Single click on existing atom: SPROUT a new bond at the optimal ChemDraw angle!
        double sproutAngle = calculateSproutAngle(startAtomId);
        double stdLen = m_document.style().standardBondLength;
        QPointF sproutPos = a1->position() + QPointF(std::cos(sproutAngle), std::sin(sproutAngle)) * stdLen;

        Atom newAt(0, m_activeElement.isEmpty() ? "C" : m_activeElement, sproutPos);
        Molecule *m = m_document.molecule(molId);
        if (m) {
            m_undoStack.beginMacro("Sprout Bond");
            auto *cmdAtom = new AddAtomCommand(&m_document, molId, newAt);
            m_undoStack.push(cmdAtom);
            uint64_t newAId = cmdAtom->atomId();
            m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, startAtomId, newAId, order, style)));
            m_undoStack.endMacro();
            emit documentModified();
            rebuildScene();
        }
    }
}

void ChemCanvas::handleRingStamp(const QPointF &pos, int ringSize, bool aromatic) {
    if (ringSize < 3) ringSize = 3;

    // 1. ChemDraw Ring Sprout / Spiro: Did the user click an existing atom?
    uint64_t hitA = hitTestAtom(pos);
    if (hitA != 0) {
        uint64_t molId = 0;
        Atom *at = m_document.findAtom(hitA, &molId);
        Molecule *mol = m_document.molecule(molId);
        if (at && mol) {
            double sproutAng = calculateSproutAngle(hitA);
            double stdLen = m_document.style().standardBondLength;
            double R = stdLen / (2.0 * std::sin(M_PI / ringSize));
            QPointF C = at->position() + QPointF(std::cos(sproutAng) * R, std::sin(sproutAng) * R);

            double phi0 = sproutAng + M_PI; // angle from C to at
            double step = 2.0 * M_PI / ringSize;

            m_undoStack.beginMacro("Sprout Ring");
            QList<uint64_t> ringAtomIds;
            ringAtomIds.append(at->id());
            for (int k = 1; k < ringSize; ++k) {
                double ang = phi0 + k * step;
                QPointF p = C + QPointF(std::cos(ang) * R, std::sin(ang) * R);
                auto *aCmd = new AddAtomCommand(&m_document, molId, Atom(0, "C", p));
                m_undoStack.push(aCmd);
                ringAtomIds.append(aCmd->atomId());
            }

            for (int k = 0; k < ringSize; ++k) {
                uint64_t id1 = ringAtomIds[k];
                uint64_t id2 = ringAtomIds[(k + 1) % ringSize];
                BondOrder bo = BondOrder::Single;
                if (aromatic) {
                    bo = (k % 2 == 0) ? BondOrder::Double : BondOrder::Single;
                }
                m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, id1, id2, bo)));
            }
            m_undoStack.endMacro();
            emit documentModified();
            rebuildScene();
            viewport()->update();
            return;
        }
    }

    // 2. ChemDraw Bond Fusion: Did the user click an existing bond?
    uint64_t hitB = hitTestBond(pos);
    if (hitB != 0) {
        uint64_t molId = 0;
        Bond *b = m_document.findBond(hitB, &molId);
        Molecule *mol = m_document.molecule(molId);
        if (b && mol) {
            Atom *a1 = mol->atom(b->atom1Id());
            Atom *a2 = mol->atom(b->atom2Id());
            if (a1 && a2) {
                QPointF p1 = a1->position();
                QPointF p2 = a2->position();
                QPointF M = (p1 + p2) * 0.5;
                QPointF v = p2 - p1;
                double L = std::hypot(v.x(), v.y());
                if (L > 0.1) {
                    QPointF u = v / L;
                    QPointF n1(-u.y(), u.x());
                    QPointF n2(u.y(), -u.x());

                    QPointF norm = n1;
                    QPointF clickVec = pos - M;
                    if (std::hypot(clickVec.x(), clickVec.y()) > 2.0) {
                        double dot1 = clickVec.x() * n1.x() + clickVec.y() * n1.y();
                        norm = (dot1 >= 0) ? n1 : n2;
                    } else {
                        QPointF cMol = mol->center();
                        QPointF outVec = M - cMol;
                        double dot1 = outVec.x() * n1.x() + outVec.y() * n1.y();
                        norm = (dot1 >= 0) ? n1 : n2;
                    }

                    double halfAngle = M_PI / ringSize;
                    double h = (L * 0.5) / std::tan(halfAngle);
                    double R = (L * 0.5) / std::sin(halfAngle);
                    QPointF C = M + norm * h;

                    double phi0 = std::atan2(p2.y() - C.y(), p2.x() - C.x());
                    double phiEnd = std::atan2(p1.y() - C.y(), p1.x() - C.x());
                    double dphi = phiEnd - phi0;
                    while (dphi > M_PI) dphi -= 2.0 * M_PI;
                    while (dphi < -M_PI) dphi += 2.0 * M_PI;

                    double totalSweep = (dphi > 0) ? (dphi - 2.0 * M_PI) : (dphi + 2.0 * M_PI);
                    double step = totalSweep / (ringSize - 1);

                    m_undoStack.beginMacro("Fuse Ring");
                    QList<uint64_t> newAtomIds;
                    for (int k = 1; k <= ringSize - 2; ++k) {
                        double ang = phi0 + k * step;
                        QPointF p = C + QPointF(std::cos(ang) * R, std::sin(ang) * R);
                        auto *aCmd = new AddAtomCommand(&m_document, molId, Atom(0, "C", p));
                        m_undoStack.push(aCmd);
                        newAtomIds.append(aCmd->atomId());
                    }

                    QList<uint64_t> path;
                    path.append(a2->id());
                    for (uint64_t nId : newAtomIds) path.append(nId);
                    path.append(a1->id());

                    bool currentBondDouble = (b->order() == BondOrder::Double);
                    for (int k = 0; k < path.size() - 1; ++k) {
                        BondOrder bo = BondOrder::Single;
                        if (aromatic) {
                            if (currentBondDouble) {
                                bo = (k % 2 == 0) ? BondOrder::Single : BondOrder::Double;
                            } else {
                                bo = (k % 2 == 0) ? BondOrder::Double : BondOrder::Single;
                            }
                        }
                        m_undoStack.push(new AddBondCommand(&m_document, molId, Bond(0, path[k], path[k+1], bo)));
                    }
                    m_undoStack.endMacro();
                    emit documentModified();
                    rebuildScene();
                    viewport()->update();
                    return;
                }
            }
        }
    }

    // 3. Clicked empty canvas -> Stamp new independent ring
    Molecule ringMol(0);
    double radius = (m_document.style().standardBondLength) / (2.0 * std::sin(M_PI / ringSize));
    double startAngle = -M_PI / 2.0;

    QList<uint64_t> aIds;
    for (int i = 0; i < ringSize; ++i) {
        double angle = startAngle + i * (2.0 * M_PI / ringSize);
        QPointF p = pos + QPointF(std::cos(angle) * radius, std::sin(angle) * radius);
        uint64_t id = ringMol.addAtom(Atom(0, "C", p));
        aIds.append(id);
    }

    for (int i = 0; i < ringSize; ++i) {
        uint64_t a1 = aIds[i];
        uint64_t a2 = aIds[(i + 1) % ringSize];
        BondOrder bOrder = BondOrder::Single;
        if (aromatic) {
            bOrder = (i % 2 == 0) ? BondOrder::Double : BondOrder::Single;
        }
        ringMol.addBond(Bond(0, a1, a2, bOrder));
    }

    m_undoStack.push(new AddMoleculeCommand(&m_document, ringMol));
    emit documentModified();
    rebuildScene();
    viewport()->update();
}

void ChemCanvas::handleChairRingStamp(const QPointF &pos, int form) {
    Molecule chairMol(0);
    double bl = m_document.style().standardBondLength;
    double scale = bl / 30.0;
    QList<QPointF> offsets;
    if (form == 1) {
        // Chair 1: slanted top-left to bottom-right
        offsets << QPointF(-24 * scale, -5 * scale)
                << QPointF(-10 * scale, -15 * scale)
                << QPointF(8 * scale, -11 * scale)
                << QPointF(24 * scale, 5 * scale)
                << QPointF(10 * scale, 15 * scale)
                << QPointF(-8 * scale, 11 * scale);
    } else {
        // Chair 2: flipped / mirrored
        offsets << QPointF(24 * scale, -5 * scale)
                << QPointF(10 * scale, -15 * scale)
                << QPointF(-8 * scale, -11 * scale)
                << QPointF(-24 * scale, 5 * scale)
                << QPointF(-10 * scale, 15 * scale)
                << QPointF(8 * scale, 11 * scale);
    }

    QList<uint64_t> aIds;
    for (const auto &off : offsets) {
        aIds.append(chairMol.addAtom(Atom(0, "C", pos + off)));
    }
    for (int i = 0; i < 6; ++i) {
        chairMol.addBond(Bond(0, aIds[i], aIds[(i + 1) % 6], BondOrder::Single));
    }
    m_undoStack.push(new AddMoleculeCommand(&m_document, chairMol));
}

void ChemCanvas::handleCyclopentadieneStamp(const QPointF &pos) {
    Molecule pentaMol(0);
    double radius = (m_document.style().standardBondLength) / (2.0 * std::sin(M_PI / 5.0));
    double startAngle = -M_PI / 2.0;

    QList<uint64_t> aIds;
    for (int i = 0; i < 5; ++i) {
        double angle = startAngle + i * (2.0 * M_PI / 5.0);
        QPointF p = pos + QPointF(std::cos(angle) * radius, std::sin(angle) * radius);
        aIds.append(pentaMol.addAtom(Atom(0, "C", p)));
    }

    // Cyclopentadiene has 2 conjugated double bonds: bonds 0-1 and 2-3
    pentaMol.addBond(Bond(0, aIds[0], aIds[1], BondOrder::Double));
    pentaMol.addBond(Bond(0, aIds[1], aIds[2], BondOrder::Single));
    pentaMol.addBond(Bond(0, aIds[2], aIds[3], BondOrder::Double));
    pentaMol.addBond(Bond(0, aIds[3], aIds[4], BondOrder::Single));
    pentaMol.addBond(Bond(0, aIds[4], aIds[0], BondOrder::Single));

    m_undoStack.push(new AddMoleculeCommand(&m_document, pentaMol));
}

void ChemCanvas::handleMassFragmentationCut(const QPointF &start, const QPointF &end) {
    QLineF cutLine(start, end);
    if (cutLine.length() < 3.0) return;

    QList<uint64_t> cutBondIds;
    uint64_t targetMolId = 0;
    for (const auto &mol : m_document.molecules()) {
        for (const auto &b : mol.bonds()) {
            const Atom *a1 = mol.atom(b.atom1Id());
            const Atom *a2 = mol.atom(b.atom2Id());
            if (!a1 || !a2) continue;
            QLineF bLine(a1->position(), a2->position());
            QPointF intersectPt;
            if (cutLine.intersects(bLine, &intersectPt) == QLineF::BoundedIntersection) {
                cutBondIds.append(b.id());
                targetMolId = mol.id();
            }
        }
    }

    GraphicObject fragObj(0, GraphicObjectType::MassFragmentation);
    fragObj.setFragStart(start);
    fragObj.setFragEnd(end);

    if (targetMolId != 0 && !cutBondIds.isEmpty()) {
        Molecule *m = m_document.molecule(targetMolId);
        if (m) {
            m_undoStack.beginMacro("Mass Fragmentation");
            m_undoStack.push(new DeleteSelectionCommand(&m_document, {}, cutBondIds, {}));
            QList<Molecule> frags = m->splitConnectedComponents();
            if (frags.size() >= 2) {
                fragObj.setFragFormula1(frags[0].formula() + "⁺");
                fragObj.setFragMass1(frags[0].exactMass());
                fragObj.setFragFormula2(frags[1].formula() + "•");
                fragObj.setFragMass2(frags[1].exactMass());
            } else if (!frags.isEmpty()) {
                fragObj.setFragFormula1(frags[0].formula());
                fragObj.setFragMass1(frags[0].exactMass());
            }
            m_undoStack.push(new AddGraphicObjectCommand(&m_document, fragObj));
            m_undoStack.endMacro();
        }
    } else {
        if (!m_document.molecules().isEmpty()) {
            const Molecule &mol = m_document.molecules().first();
            fragObj.setFragFormula1(mol.formula().isEmpty() ? "C₇H₇⁺" : mol.formula() + "⁺");
            fragObj.setFragMass1(mol.exactMass() > 0 ? mol.exactMass() * 0.75 : 91.05);
            fragObj.setFragFormula2("C₂H₅•");
            fragObj.setFragMass2(29.04);
        } else {
            fragObj.setFragFormula1("C₆H₅⁺");
            fragObj.setFragMass1(77.039);
            fragObj.setFragFormula2("CH₃•");
            fragObj.setFragMass2(15.023);
        }
        m_undoStack.push(new AddGraphicObjectCommand(&m_document, fragObj));
    }
}

void ChemCanvas::handleOrbitalStamp(const QPointF &pos, uint64_t onAtomId, OrbitalType type) {
    GraphicObject orb(0, GraphicObjectType::Orbital);
    orb.setPosition(pos);
    orb.setOrbitalType(type);
    orb.setOrbitalSize(22.0);

    if (onAtomId != 0) {
        uint64_t molId = 0;
        Atom *at = m_document.findAtom(onAtomId, &molId);
        Molecule *mol = m_document.molecule(molId);
        if (at && mol) {
            orb.setPosition(at->position());
            auto bonds = mol->connectedBonds(at->id());
            if (!bonds.isEmpty()) {
                QPointF away(0, 0);
                for (uint64_t bId : bonds) {
                    const Bond *b = mol->bond(bId);
                    if (b) {
                        uint64_t other = (b->atom1Id() == at->id()) ? b->atom2Id() : b->atom1Id();
                        const Atom *oAt = mol->atom(other);
                        if (oAt) away += (at->position() - oAt->position());
                    }
                }
                double ang = std::atan2(away.y(), away.x()) * 180.0 / M_PI;
                orb.setOrbitalAngle(ang);
            }
        }
    }
    m_undoStack.push(new AddGraphicObjectCommand(&m_document, orb));
}

void ChemCanvas::handleSequenceStamp(const QPointF &pos, const QString &type) {
    GraphicObject seq(0, GraphicObjectType::MonomerSequence);
    seq.setPosition(pos);
    if (type == "rna") {
        seq.setMonomers({"A", "U", "G", "C"});
    } else if (type == "dna") {
        seq.setMonomers({"dA", "dT", "dG", "dC"});
    } else {
        // Image 9 Parity: Insulin monomer sequence beads
        auto graph = BiopolymerEngine::instance().parseBILN(BiopolymerEngine::getPresetInsulinBILN());
        QStringList mList;
        for (const auto &b : graph.beads) mList.append(b.code);
        seq.setMonomers(mList);
    }
    m_undoStack.push(new AddGraphicObjectCommand(&m_document, seq));
}

void ChemCanvas::handleTemplateStamp(const QPointF &pos, const QString &templateName) {
    auto item = StructureLibrary::instance().getTemplateByName(templateName);
    if (item.molecule.atomCount() > 0) {
        Molecule tMol = item.molecule;
        QRectF b = tMol.boundingRect();
        QPointF delta = pos - b.center();
        tMol.translate(delta);
        m_undoStack.push(new AddMoleculeCommand(&m_document, tMol));
        for (auto g : item.accompanyingGraphics) {
            g.translate(delta);
            m_undoStack.push(new AddGraphicObjectCommand(&m_document, g));
        }
        return;
    }

    Molecule tMol(0);
    double l = m_document.style().standardBondLength;

    if (templateName == "Anthracene") {
        handleRingStamp(pos + QPointF(-l * 1.732, 0), 6, true);
        handleRingStamp(pos, 6, true);
        handleRingStamp(pos + QPointF(l * 1.732, 0), 6, true);
        return;
    }

    // Default Norbornane (Bicyclo[2.2.1]heptane)
    uint64_t a1 = tMol.addAtom(Atom(0, "C", pos + QPointF(-l, -l * 0.5)));
    uint64_t a2 = tMol.addAtom(Atom(0, "C", pos + QPointF(0, -l)));
    uint64_t a3 = tMol.addAtom(Atom(0, "C", pos + QPointF(l, -l * 0.5)));
    uint64_t a4 = tMol.addAtom(Atom(0, "C", pos + QPointF(l, l * 0.5)));
    uint64_t a5 = tMol.addAtom(Atom(0, "C", pos + QPointF(0, l * 0.8)));
    uint64_t a6 = tMol.addAtom(Atom(0, "C", pos + QPointF(-l, l * 0.5)));
    uint64_t a7 = tMol.addAtom(Atom(0, "C", pos + QPointF(0, -l * 0.1)));

    tMol.addBond(Bond(0, a1, a2, BondOrder::Single));
    tMol.addBond(Bond(0, a2, a3, BondOrder::Single));
    tMol.addBond(Bond(0, a3, a4, BondOrder::Single));
    tMol.addBond(Bond(0, a4, a5, BondOrder::Single));
    tMol.addBond(Bond(0, a5, a6, BondOrder::Single));
    tMol.addBond(Bond(0, a6, a1, BondOrder::Single));
    tMol.addBond(Bond(0, a2, a7, BondOrder::Single));
    tMol.addBond(Bond(0, a5, a7, BondOrder::Single));

    m_undoStack.push(new AddMoleculeCommand(&m_document, tMol));
}

void ChemCanvas::handleQueryStamp(const QPointF &pos, uint64_t onAtomId, uint64_t onBondId, const QString &symbol) {
    if (onAtomId != 0) {
        m_undoStack.push(new ChangeAtomElementCommand(&m_document, onAtomId, symbol.isEmpty() ? "A" : symbol));
    } else if (onBondId != 0) {
        m_undoStack.push(new ChangeBondOrderCommand(&m_document, onBondId, BondOrder::Single, BondStyle::Dashed));
    } else {
        GraphicObject qObj(0, GraphicObjectType::QueryAnnotation);
        qObj.setPosition(pos);
        qObj.setQuerySymbol(symbol.isEmpty() ? "A" : symbol);
        m_undoStack.push(new AddGraphicObjectCommand(&m_document, qObj));
    }
}

void ChemCanvas::handlePerspectiveDrag(const QPointF &start, const QPointF &current) {
    QPointF delta = current - start;
    double rotY = delta.x() * 0.015;
    double rotX = -delta.y() * 0.015;

    double cosY = std::cos(rotY), sinY = std::sin(rotY);
    double cosX = std::cos(rotX), sinX = std::sin(rotX);
    double d = 600.0;

    for (auto it = m_perspective3DOrig.begin(); it != m_perspective3DOrig.end(); ++it) {
        Atom *at = m_document.findAtom(it.key());
        if (!at) continue;

        double x0 = it.value().x;
        double y0 = it.value().y;
        double z0 = it.value().z;

        double x1 = x0 * cosY + z0 * sinY;
        double z1 = -x0 * sinY + z0 * cosY;

        double y2 = y0 * cosX - z1 * sinX;
        double z2 = y0 * sinX + z1 * cosX;

        double factor = d / (d - z2);
        double px = m_perspectiveCenter.x() + x1 * factor;
        double py = m_perspectiveCenter.y() + y2 * factor;

        at->setPosition(QPointF(px, py));
    }
    emit documentModified();
    viewport()->update();
}

void ChemCanvas::handleChainDrag(const QPointF &start, const QPointF &end) {
    QPointF v = end - start;
    double dist = std::hypot(v.x(), v.y());
    double bondLen = m_document.style().standardBondLength;
    int numBonds = std::max(1, static_cast<int>(std::round(dist / bondLen)));

    uint64_t startMolId = m_dragStartMolId;
    uint64_t startAtomId = (m_dragStartAtomId != 0) ? m_dragStartAtomId : hitTestAtom(start, 12.0, &startMolId);
    uint64_t endMolId = 0;
    uint64_t endAtomId = hitTestAtom(end, 12.0, &endMolId);

    Atom *startAt = nullptr;
    if (startMolId != 0) {
        Molecule *m = m_document.molecule(startMolId);
        if (m) startAt = m->atom(startAtomId);
    }
    if (!startAt && startAtomId != 0) startAt = m_document.findAtom(startAtomId, &startMolId);

    Atom *endAt = nullptr;
    if (endMolId != 0) {
        Molecule *m = m_document.molecule(endMolId);
        if (m) endAt = m->atom(endAtomId);
    }
    if (!endAt && endAtomId != 0) endAt = m_document.findAtom(endAtomId, &endMolId);

    double dirAngle = std::atan2(v.y(), v.x());

    if (startAt) {
        // Dragging chain from an existing atom in startMolId!
        m_undoStack.beginMacro("Draw Chain");

        uint64_t lastId = startAtomId;
        for (int i = 1; i <= numBonds; ++i) {
            if (i == numBonds && endAt && (endAtomId != startAtomId || endMolId != startMolId)) {
                // Last bond connects to existing end atom!
                if (endMolId == startMolId) {
                    Molecule *m = m_document.molecule(startMolId);
                    if (m && !m->findBondBetween(lastId, endAtomId)) {
                        m_undoStack.push(new AddBondCommand(&m_document, startMolId, Bond(0, lastId, endAtomId, BondOrder::Single)));
                    }
                } else {
                    MergeEndpoint ep1(startMolId, lastId);
                    MergeEndpoint ep2(endMolId, endAtomId);
                    m_undoStack.push(new ConnectAndMergeMoleculesCommand(&m_document, ep1, ep2, BondOrder::Single));
                }
                break;
            }

            double d = i * bondLen;
            double zigZagOffset = (i % 2 == 1) ? (bondLen * 0.4) : 0.0;
            QPointF p = start + QPointF(std::cos(dirAngle) * d - std::sin(dirAngle) * zigZagOffset,
                                        std::sin(dirAngle) * d + std::cos(dirAngle) * zigZagOffset);
            auto *aCmd = new AddAtomCommand(&m_document, startMolId, Atom(0, "C", p));
            m_undoStack.push(aCmd);
            uint64_t newId = aCmd->atomId();
            m_undoStack.push(new AddBondCommand(&m_document, startMolId, Bond(0, lastId, newId, BondOrder::Single)));
            lastId = newId;
        }

        m_undoStack.endMacro();
        emit documentModified();
        rebuildScene();
        viewport()->update();
        return;
    }

    if (endAt) {
        // Started in empty space, ended on existing atom
        m_undoStack.beginMacro("Draw Chain");
        uint64_t lastId = endAtomId;
        for (int i = 1; i <= numBonds; ++i) {
            double d = i * bondLen;
            double zigZagOffset = (i % 2 == 1) ? (bondLen * 0.4) : 0.0;
            QPointF p = end - QPointF(std::cos(dirAngle) * d - std::sin(dirAngle) * zigZagOffset,
                                      std::sin(dirAngle) * d + std::cos(dirAngle) * zigZagOffset);
            auto *aCmd = new AddAtomCommand(&m_document, endMolId, Atom(0, "C", p));
            m_undoStack.push(aCmd);
            uint64_t newId = aCmd->atomId();
            m_undoStack.push(new AddBondCommand(&m_document, endMolId, Bond(0, lastId, newId, BondOrder::Single)));
            lastId = newId;
        }
        m_undoStack.endMacro();
        emit documentModified();
        rebuildScene();
        viewport()->update();
        return;
    }

    // Both in empty space -> create new molecule
    Molecule chainMol(0);
    uint64_t lastId = 0;
    for (int i = 0; i <= numBonds; ++i) {
        double d = i * bondLen;
        double zigZagOffset = (i % 2 == 0) ? 0.0 : (bondLen * 0.4);
        QPointF p = start + QPointF(std::cos(dirAngle) * d - std::sin(dirAngle) * zigZagOffset,
                                    std::sin(dirAngle) * d + std::cos(dirAngle) * zigZagOffset);
        uint64_t id = chainMol.addAtom(Atom(0, "C", p));
        if (lastId != 0) {
            chainMol.addBond(Bond(0, lastId, id, BondOrder::Single));
        }
        lastId = id;
    }

    m_undoStack.push(new AddMoleculeCommand(&m_document, chainMol));
    emit documentModified();
    rebuildScene();
    viewport()->update();
}

void ChemCanvas::handleReactionArrowDrag(const QPointF &start, const QPointF &end, ReactionArrowType type) {
    Reaction rxn(0);
    ReactionArrow arrow(0, type, start, end);
    rxn.setArrow(arrow);
    m_document.addReaction(rxn);
    viewport()->update();
}

void ChemCanvas::handleCurvedArrowDrag(const QPointF &start, const QPointF &end, bool singleBarb) {
    GraphicObject curved(0, GraphicObjectType::CurvedArrow);
    curved.setPosition(start);
    curved.setEndPoint(end);
    curved.setSingleBarb(singleBarb);
    QPointF mid = (start + end) / 2.0;
    QPointF normal(-(end.y() - start.y()) * 0.3, (end.x() - start.x()) * 0.3);
    curved.setControlPoint1(mid + normal);
    curved.setControlPoint2(mid + normal);
    m_undoStack.push(new AddGraphicObjectCommand(&m_document, curved));
}

void ChemCanvas::handleBracketCreation(const QRectF &rect, BracketType type) {
    GraphicObject brk(0, GraphicObjectType::Bracket);
    brk.setRect(rect);
    brk.setBracketType(type);
    if (type == BracketType::Polymer) brk.setBracketLabel("n");
    else if (type == BracketType::TransitionState) brk.setBracketLabel("‡");
    else if (type == BracketType::Round) brk.setBracketLabel("");
    else brk.setBracketLabel("");
    m_undoStack.push(new AddGraphicObjectCommand(&m_document, brk));
}

void ChemCanvas::handleShapeCreation(const QPointF &p1, const QPointF &p2, ShapeType type) {
    QRectF r = QRectF(p1, p2).normalized();
    if (r.width() < 3 && r.height() < 3) return;
    GraphicObject sObj(0, GraphicObjectType::Shape);
    sObj.setPosition(r.topLeft());
    sObj.setRect(r);
    sObj.setShapeType(type);
    sObj.setStrokeWidth(1.5);
    sObj.setColor(Qt::black);
    m_undoStack.push(new AddGraphicObjectCommand(&m_document, sObj));
}

void ChemCanvas::handleTlcStamp(const QPointF &pos) {
    GraphicObject tlc(0, GraphicObjectType::TLCPlate);
    tlc.setPosition(pos);
    tlc.setRect(QRectF(0, 0, 140, 180));
    tlc.setTlcLanes(4);
    tlc.setTlcOrigin(25.0);
    tlc.setTlcSolventFront(150.0);

    // Initial sample spots
    tlc.addTlcSpot({1, 0.45, 12, 8, QColor(0x34, 0x98, 0xdb), 0.0, true, false});
    tlc.addTlcSpot({2, 0.65, 12, 8, QColor(0xe7, 0x4c, 0x3c), 0.1, true, true});
    tlc.addTlcSpot({3, 0.25, 12, 8, QColor(0x2e, 0xcc, 0x71), 0.0, true, false});
    tlc.addTlcSpot({3, 0.70, 12, 8, QColor(0xe6, 0x7e, 0x22), 0.0, true, true});

    m_undoStack.push(new AddGraphicObjectCommand(&m_document, tlc));
}

void ChemCanvas::handlePlasmidStamp(const QPointF &pos) {
    GraphicObject plasmid(0, GraphicObjectType::PlasmidMap);
    plasmid.setPosition(pos);
    plasmid.setPlasmidRadius(75.0);
    plasmid.setPlasmidTotalBp(5400);

    plasmid.addPlasmidFeature({"AmpR", 300, 1200, QColor(0x27, 0xae, 0x60), true, "Resistance"});
    plasmid.addPlasmidFeature({"ori", 1600, 2200, QColor(0x8e, 0x44, 0xad), true, "Origin"});
    plasmid.addPlasmidFeature({"GFP", 2600, 3320, QColor(0x29, 0x80, 0xb9), true, "CDS"});
    plasmid.addPlasmidFeature({"CMV promoter", 3500, 4100, QColor(0xe6, 0x7e, 0x22), true, "Promoter"});

    plasmid.addRestrictionSite({"EcoRI", 450});
    plasmid.addRestrictionSite({"BamHI", 2550});
    plasmid.addRestrictionSite({"HindIII", 4200});

    m_undoStack.push(new AddGraphicObjectCommand(&m_document, plasmid));
}

void ChemCanvas::setDarkMode(bool dark) {
    m_isDarkMode = dark;
    setBackgroundBrush(ThemeManager::instance().color(ColorToken::CanvasWorkspace));
    viewport()->update();
}

void ChemCanvas::drawBackground(QPainter *painter, const QRectF &rect) {
    Q_UNUSED(rect);
    painter->save();

    // Drafting workspace surrounding the document page
    const ThemeManager &theme = ThemeManager::instance();
    painter->fillRect(sceneRect(), theme.color(ColorToken::CanvasWorkspace));

    // Page white paper
    QSizeF pSize = m_document.pageSetup().pageSize();
    QRectF pageRect(100, 100, pSize.width(), pSize.height());

    // Soft realistic drop shadow
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, m_isDarkMode ? 80 : 65));
    painter->drawRect(pageRect.translated(4, 4));

    // Page surface
    painter->setBrush(theme.color(ColorToken::CanvasPage));
    painter->setPen(QPen(theme.color(ColorToken::BorderMedium), 1));
    painter->drawRect(pageRect);

    // Grid dots if enabled
    if (m_document.pageSetup().showGrid) {
        painter->setPen(QPen(theme.color(ColorToken::CanvasGrid), 1));
        double g = m_document.pageSetup().gridSize;
        for (double x = pageRect.left() + g; x < pageRect.right(); x += g) {
            for (double y = pageRect.top() + g; y < pageRect.bottom(); y += g) {
                painter->drawPoint(QPointF(x, y));
            }
        }
    }

    // Page Rulers (ChemDraw standard document rulers along top and left borders)
    if (m_showRulers) {
        drawPageRulers(painter, pageRect);
    }

    // Interactive Crosshair Guide (ChemDraw Ctrl+H)
    if (m_showCrosshairs) {
        painter->setPen(QPen(m_isDarkMode ? QColor(0x00, 0xa2, 0xed, 150) : QColor(0x00, 0x78, 0xd4, 150), 1, Qt::DashLine));
        painter->drawLine(QPointF(pageRect.left(), m_dragCurrentScenePos.y()), QPointF(pageRect.right(), m_dragCurrentScenePos.y()));
        painter->drawLine(QPointF(m_dragCurrentScenePos.x(), pageRect.top()), QPointF(m_dragCurrentScenePos.x(), pageRect.bottom()));
    }

    drawSceneObjects(painter);
    painter->restore();
}

void ChemCanvas::drawPageRulers(QPainter *painter, const QRectF &pageRect) {
    painter->save();
    double rulerThickness = 16.0;
    QRectF topRuler(pageRect.left(), pageRect.top() - rulerThickness, pageRect.width(), rulerThickness);
    QRectF leftRuler(pageRect.left() - rulerThickness, pageRect.top(), rulerThickness, pageRect.height());

    QColor rBg(0xf0, 0xf2, 0xf5);
    QColor rBorder(0xd1, 0xd5, 0xdb);
    QColor rText(0x4b, 0x55, 0x63);
    QColor rTick(0x88, 0x88, 0x88);

    painter->fillRect(topRuler, rBg);
    painter->fillRect(leftRuler, rBg);
    painter->setPen(QPen(rBorder, 1));
    painter->drawRect(topRuler);
    painter->drawRect(leftRuler);

    // Top Ruler Ticks (Every 10pt small, 36pt medium, 72pt major with numerical label)
    QFont rf("Helvetica", 7);
    painter->setFont(rf);
    for (double x = 0; x <= pageRect.width(); x += 10.0) {
        double px = pageRect.left() + x;
        if (static_cast<int>(x) % 72 == 0) {
            painter->setPen(QPen(rTick, 1.2));
            painter->drawLine(QPointF(px, topRuler.bottom() - 8), QPointF(px, topRuler.bottom()));
            painter->setPen(rText);
            painter->drawText(QRectF(px - 15, topRuler.top() + 1, 30, 8), Qt::AlignCenter, QString::number(static_cast<int>(x / 72)));
        } else if (static_cast<int>(x) % 36 == 0) {
            painter->setPen(QPen(rTick, 1));
            painter->drawLine(QPointF(px, topRuler.bottom() - 5), QPointF(px, topRuler.bottom()));
        } else {
            painter->setPen(QPen(rTick, 0.8));
            painter->drawLine(QPointF(px, topRuler.bottom() - 3), QPointF(px, topRuler.bottom()));
        }
    }

    // Left Ruler Ticks
    for (double y = 0; y <= pageRect.height(); y += 10.0) {
        double py = pageRect.top() + y;
        if (static_cast<int>(y) % 72 == 0) {
            painter->setPen(QPen(rTick, 1.2));
            painter->drawLine(QPointF(leftRuler.right() - 8, py), QPointF(leftRuler.right(), py));
            painter->setPen(rText);
            painter->drawText(QRectF(leftRuler.left() + 1, py - 4, 8, 8), Qt::AlignCenter, QString::number(static_cast<int>(y / 72)));
        } else if (static_cast<int>(y) % 36 == 0) {
            painter->setPen(QPen(rTick, 1));
            painter->drawLine(QPointF(leftRuler.right() - 5, py), QPointF(leftRuler.right(), py));
        } else {
            painter->setPen(QPen(rTick, 0.8));
            painter->drawLine(QPointF(leftRuler.right() - 3, py), QPointF(leftRuler.right(), py));
        }
    }

    // Mouse Tracking Position Indicator on Rulers (red hairline)
    if (pageRect.contains(m_dragCurrentScenePos)) {
        painter->setPen(QPen(QColor(0xd3, 0x2f, 0x2f), 1.5));
        painter->drawLine(QPointF(m_dragCurrentScenePos.x(), topRuler.top()), QPointF(m_dragCurrentScenePos.x(), topRuler.bottom()));
        painter->drawLine(QPointF(leftRuler.left(), m_dragCurrentScenePos.y()), QPointF(leftRuler.right(), m_dragCurrentScenePos.y()));
    }

    painter->restore();
}

void ChemCanvas::drawSceneObjects(QPainter *painter) {
    // Render molecules
    for (const auto &mol : m_document.molecules()) {
        if (!mol.isVisible()) continue;
        renderMolecule(painter, mol);
    }

    // Render reactions
    for (const auto &rxn : m_document.reactions()) {
        renderReaction(painter, rxn);
    }

    // Render graphic objects
    for (const auto &g : m_document.graphicObjects()) {
        if (!g.isVisible()) continue;
        renderGraphicObject(painter, g);
    }

    // Render interactive previews and selection box
    renderInteractivePreview(painter);
    renderSelectionBox(painter);
}

void ChemCanvas::renderMolecule(QPainter *painter, const Molecule &mol) {
    const auto &style = m_document.style();
    double lw = style.lineWidth;
    QPen defaultBondPen(Qt::black, lw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    QPen selectedBondPen(QColor(0x00, 0x78, 0xd4), lw + 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    QPen hoveredBondPen(QColor(0x28, 0xa7, 0x45), lw + 0.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    QMap<uint64_t, int> iupacNumbers;
    if (m_showIupacAtomNumbers) {
        iupacNumbers = IupacNaming::computeIupacAtomNumbering(mol);
    }

    // 1. Ring Fills (Image 6, 10)
    for (const auto &ring : mol.findRings()) {
        QPolygonF poly;
        bool hasRingHighlight = false;
        QColor ringCol;
        for (uint64_t aId : ring) {
            const auto *at = mol.atom(aId);
            if (at) {
                poly << at->position();
                if (at->highlightColor().isValid() && at->highlightColor() != Qt::transparent) {
                    hasRingHighlight = true;
                    ringCol = at->highlightColor();
                }
            }
        }
        if (hasRingHighlight && poly.size() >= 3) {
            painter->save();
            ringCol.setAlpha(45);
            painter->setBrush(ringCol);
            painter->setPen(Qt::NoPen);
            painter->drawPolygon(poly);
            painter->restore();
        }
    }

    // Render bonds first so atom labels knock them out cleanly
    for (const auto &b : mol.bonds()) {
        const Atom *a1 = mol.atom(b.atom1Id());
        const Atom *a2 = mol.atom(b.atom2Id());
        if (!a1 || !a2) continue;

        QPointF p1 = a1->position();
        QPointF p2 = a2->position();
        QPointF v = p2 - p1;
        double len = std::hypot(v.x(), v.y());
        if (len < 1e-4) continue;
        QPointF u = v / len;
        QPointF perp(-u.y(), u.x());

        // 1. Permanent Bond Highlight (Image 1, 3, 7, 9, 10)
        if (b.highlightColor().isValid() && b.highlightColor() != Qt::transparent) {
            painter->save();
            QColor hc = b.highlightColor();
            hc.setAlpha(115);
            painter->setPen(QPen(hc, 14.0, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(p1, p2);
            painter->restore();
        }

        // 2. Diagnostic Problem Highlight (Image 4)
        if (m_problemBondId == b.id()) {
            painter->save();
            painter->setPen(QPen(QColor(0xff, 0x6e, 0x40, 150), 16.0, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(p1, p2);
            painter->restore();
        }

        bool isSel = m_selectedBondIds.contains(b.id());
        bool isHov = (m_hoveredBondId == b.id());
        double bThickness = (b.customThickness() > 0.0) ? b.customThickness() : lw;
        QColor bColor = (b.color() != Qt::black) ? b.color() : Qt::black;
        QPen actualDefaultPen(bColor, bThickness, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        QPen actualSelectedPen(QColor(0x00, 0x78, 0xd4), bThickness + 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        QPen actualHoveredPen(QColor(0x28, 0xa7, 0x45), bThickness + 0.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter->setPen(isSel ? actualSelectedPen : (isHov ? actualHoveredPen : actualDefaultPen));

        if (isSel) {
            painter->save();
            painter->setPen(QPen(QColor(0x00, 0x78, 0xd4, 70), 10.0, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(p1, p2);
            painter->restore();
        }

        if (isHov && !isSel) {
            // ChemDraw authentic bond hotspot: light blue highlight rectangle
            painter->save();
            painter->setPen(QPen(QColor(0x33, 0x99, 0xff, 180), 1.0));
            painter->setBrush(QColor(0x64, 0xb5, 0xf6, 80));
            QPolygonF bondBox;
            double bw = 5.0;
            bondBox << (p1 + perp * bw - u * 3.0)
                    << (p2 + perp * bw + u * 3.0)
                    << (p2 - perp * bw + u * 3.0)
                    << (p1 - perp * bw - u * 3.0);
            painter->drawPolygon(bondBox);
            painter->restore();
        }

        if (b.order() == BondOrder::Single) {
            if (b.style() == BondStyle::Wedge) {
                // Stereochemical solid wedge (Up)
                QPolygonF wedge;
                double w = style.boldBondWidth * 1.8;
                wedge << p1 << (p2 + perp * w) << (p2 - perp * w);
                painter->setBrush(isSel ? QColor(0x00, 0x78, 0xd4) : Qt::black);
                painter->drawPolygon(wedge);
            } else if (b.style() == BondStyle::HashedWedge) {
                // Stereochemical hashed wedge (Down)
                int numHashes = std::max(4, static_cast<int>(len / style.hashSpacing));
                for (int i = 1; i <= numHashes; ++i) {
                    double t = static_cast<double>(i) / numHashes;
                    QPointF mid = p1 + v * t;
                    double hw = (style.boldBondWidth * 1.8) * t;
                    painter->drawLine(mid - perp * hw, mid + perp * hw);
                }
            } else if (b.style() == BondStyle::Hashed) {
                // Uniform hashed bond
                int numHashes = std::max(4, static_cast<int>(len / style.hashSpacing));
                double hw = style.boldBondWidth * 1.2;
                for (int i = 1; i <= numHashes; ++i) {
                    double t = static_cast<double>(i) / (numHashes + 1);
                    QPointF mid = p1 + v * t;
                    painter->drawLine(mid - perp * hw, mid + perp * hw);
                }
            } else if (b.style() == BondStyle::HollowWedge) {
                // Hollow wedged bond
                QPolygonF wedge;
                double w = style.boldBondWidth * 1.8;
                wedge << p1 << (p2 + perp * w) << (p2 - perp * w);
                painter->setPen(QPen(isSel ? QColor(0x00, 0x78, 0xd4) : Qt::black, style.lineWidth));
                painter->setBrush(Qt::white);
                painter->drawPolygon(wedge);
            } else if (b.style() == BondStyle::Bold) {
                // Bold bond
                painter->setPen(QPen(isSel ? QColor(0x00, 0x78, 0xd4) : Qt::black, style.boldBondWidth * 2.2, Qt::SolidLine, Qt::RoundCap));
                painter->drawLine(p1, p2);
            } else if (b.style() == BondStyle::Dashed) {
                QPen dashPen = painter->pen();
                dashPen.setStyle(Qt::DashLine);
                painter->setPen(dashPen);
                painter->drawLine(p1, p2);
            } else if (b.style() == BondStyle::Wavy) {
                // Wavy bond
                QPainterPath wave;
                wave.moveTo(p1);
                int steps = std::max(4, static_cast<int>(len / 6.0));
                for (int i = 1; i <= steps; ++i) {
                    double t = static_cast<double>(i) / steps;
                    double amp = (i % 2 == 1) ? 3.0 : -3.0;
                    wave.lineTo(p1 + v * t + perp * amp);
                }
                painter->drawPath(wave);
            } else {
                painter->drawLine(p1, p2);
            }
        } else if (b.order() == BondOrder::Double) {
            if (b.style() == BondStyle::DoubleCentered) {
                double offset = style.bondSpacing * 0.5;
                painter->drawLine(p1 + perp * offset, p2 + perp * offset);
                painter->drawLine(p1 - perp * offset, p2 - perp * offset);
            } else if (b.style() == BondStyle::DoubleRing) {
                painter->drawLine(p1, p2);
                painter->drawLine(p1 + perp * style.bondSpacing * 0.7, p2 + perp * style.bondSpacing * 0.7);
            } else if (b.style() == BondStyle::DoubleEither) {
                painter->drawLine(p1, p2);
                QPainterPath wave;
                wave.moveTo(p1 + perp * style.bondSpacing * 0.7);
                int steps = std::max(4, static_cast<int>(len / 6.0));
                for (int i = 1; i <= steps; ++i) {
                    double t = static_cast<double>(i) / steps;
                    double amp = (i % 2 == 1) ? 2.5 : -2.5;
                    wave.lineTo(p1 + v * t + perp * (style.bondSpacing * 0.7 + amp));
                }
                painter->drawPath(wave);
            } else {
                double offset = style.bondSpacing * 0.5;
                painter->drawLine(p1 + perp * offset, p2 + perp * offset);
                painter->drawLine(p1 - perp * offset, p2 - perp * offset);
            }
        } else if (b.order() == BondOrder::Triple) {
            double offset = style.bondSpacing * 0.7;
            painter->drawLine(p1, p2);
            painter->drawLine(p1 + perp * offset, p2 + perp * offset);
            painter->drawLine(p1 - perp * offset, p2 - perp * offset);
        } else if (b.order() == BondOrder::Quadruple) {
            double o1 = style.bondSpacing * 0.35;
            double o2 = style.bondSpacing * 1.05;
            painter->drawLine(p1 + perp * o1, p2 + perp * o1);
            painter->drawLine(p1 - perp * o1, p2 - perp * o1);
            painter->drawLine(p1 + perp * o2, p2 + perp * o2);
            painter->drawLine(p1 - perp * o2, p2 - perp * o2);
        } else if (b.order() == BondOrder::Aromatic) {
            painter->drawLine(p1, p2);
            QPen dashPen = painter->pen();
            dashPen.setStyle(Qt::DashLine);
            painter->setPen(dashPen);
            painter->drawLine(p1 + perp * style.bondSpacing * 0.6, p2 + perp * style.bondSpacing * 0.6);
        } else if (b.order() == BondOrder::Dative) {
            painter->drawLine(p1, p2);
            QPolygonF tip;
            tip << p2 << (p2 - u * 9.0 + perp * 4.0) << (p2 - u * 9.0 - perp * 4.0);
            painter->setBrush(isSel ? QColor(0x00, 0x78, 0xd4) : Qt::black);
            painter->drawPolygon(tip);
        } else if (b.order() == BondOrder::Any) {
            painter->drawLine(p1, p2);
            QPointF mid = (p1 + p2) / 2.0;
            QFont font("Helvetica", 9, QFont::Bold);
            painter->setFont(font);
            painter->drawText(QRectF(mid.x() - 10, mid.y() - 10, 20, 20), Qt::AlignCenter, "?");
        } else if (b.order() == BondOrder::SingleOrDouble) {
            painter->drawLine(p1, p2);
            QPen dashPen = painter->pen();
            dashPen.setStyle(Qt::DashLine);
            painter->setPen(dashPen);
            painter->drawLine(p1 + perp * style.bondSpacing * 0.6, p2 + perp * style.bondSpacing * 0.6);
        } else if (b.order() == BondOrder::SingleOrAromatic) {
            painter->drawLine(p1, p2);
            QPointF mid = (p1 + p2) / 2.0;
            QFont font("Helvetica", 7, QFont::Bold);
            painter->setFont(font);
            painter->drawText(QRectF(mid.x() - 12, mid.y() - 8, 24, 16), Qt::AlignCenter, "Ar");
        } else if (b.order() == BondOrder::DoubleOrAromatic) {
            double offset = style.bondSpacing * 0.5;
            painter->drawLine(p1 + perp * offset, p2 + perp * offset);
            painter->drawLine(p1 - perp * offset, p2 - perp * offset);
            QPointF mid = (p1 + p2) / 2.0;
            QFont font("Helvetica", 7, QFont::Bold);
            painter->setFont(font);
            painter->drawText(QRectF(mid.x() - 12, mid.y() - 8, 24, 16), Qt::AlignCenter, "Ar");
        }

        // Alkene stereolabel (E/Z) indicator (Image 8 Parity)
        if (!b.stereoLabel().isEmpty()) {
            painter->save();
            QFont stereoFont("Helvetica", 9, QFont::Bold);
            stereoFont.setItalic(true);
            painter->setFont(stereoFont);
            painter->setPen(QColor(0x00, 0x50, 0xc8));
            QPointF mid = (p1 + p2) / 2.0 + perp * 10.0;
            painter->drawText(mid, b.stereoLabel());
            painter->restore();
        }
    }

    // Render atoms
    QFont font(style.fontFamily, style.fontSize, QFont::Bold);
    painter->setFont(font);
    QFontMetrics fm(font);

    for (const auto &at : mol.atoms()) {
        QPointF p = at.position();
        bool isSel = m_selectedAtomIds.contains(at.id());
        bool isHov = (m_hoveredAtomId == at.id());

        // 1. Permanent Atom Highlight (Image 1, 3, 7, 10)
        if (at.highlightColor().isValid() && at.highlightColor() != Qt::transparent) {
            painter->save();
            QColor hc = at.highlightColor();
            hc.setAlpha(115);
            painter->setPen(Qt::NoPen);
            painter->setBrush(hc);
            painter->drawEllipse(p, 13.0, 13.0);
            painter->restore();
        }

        // 2. Diagnostic Problem Highlight (Image 4)
        if (m_problemAtomId == at.id()) {
            painter->save();
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(0xff, 0x6e, 0x40, 150));
            painter->drawEllipse(p, 15.0, 15.0);
            painter->restore();
        }

        // Selection halo
        if (isSel) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(0x00, 0x78, 0xd4, 70));
            painter->drawEllipse(p, 12, 12);
        } else if (isHov) {
            // ChemDraw authentic atom hotspot: light blue circle with green center dot
            painter->setPen(QPen(QColor(0x33, 0x99, 0xff, 180), 1.2));
            painter->setBrush(QColor(0x64, 0xb5, 0xf6, 70));
            painter->drawEllipse(p, 10, 10);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(0x28, 0xa7, 0x45)); // ChemDraw vibrant green dot
            painter->drawEllipse(p, 2.5, 2.5);
        }

        // Chemical valence warning indicator (ChemDraw red dashed box)
        if (m_showChemicalWarnings && mol.hasValenceViolation(at.id())) {
            painter->save();
            painter->setPen(QPen(QColor(0xd9, 0x1e, 0x18), 1.2, Qt::DashLine));
            painter->setBrush(QColor(0xd9, 0x1e, 0x18, 35));
            painter->drawRoundedRect(QRectF(p.x() - 11, p.y() - 11, 22, 22), 3, 3);
            painter->restore();
        }

        // IUPAC canonical atom number indicator (deep red font matching Image 6)
        if (m_showIupacAtomNumbers) {
            painter->save();
            QFont numFont("Helvetica", 8, QFont::Bold);
            painter->setFont(numFont);
            painter->setPen(QColor(0xc0, 0x39, 0x2b)); // Deep red matching ChemDraw Image 6
            int num = iupacNumbers.contains(at.id()) ? iupacNumbers[at.id()] : static_cast<int>(at.id());
            painter->drawText(QPointF(p.x() - 15, p.y() - 5), QString::number(num));
            painter->restore();
        }

        // Implicit carbon check: if carbon, connected to bonds, no charge, no radical, no custom label, element type -> don't draw label
        bool isSkeletalCarbon = (at.element() == "C" && at.labelType() == AtomLabelType::Element &&
                                 mol.connectedBonds(at.id()).size() > 0 &&
                                 at.formalCharge() == 0 && at.radical() == RadicalType::None &&
                                 at.isotope() == 0 && at.customLabel().isEmpty());

        // Skip static text rendering if this atom is currently being edited with the inline editor
        if (!isSkeletalCarbon && m_editingAtomId != at.id()) {
            QString rawLabel = at.displayLabel();
            QString labelToDraw = rawLabel;

            // Check if label should be reversed based on bond directions
            bool reverse = false;
            if (at.labelAlignment() == AtomLabelAlignment::Right) {
                reverse = true;
            } else if (at.labelAlignment() == AtomLabelAlignment::Auto && mol.connectedBonds(at.id()).size() > 0) {
                bool allRight = true;
                for (uint64_t bId : mol.connectedBonds(at.id())) {
                    const Bond *b = mol.bond(bId);
                    if (b) {
                        uint64_t otherId = (b->atom1Id() == at.id()) ? b->atom2Id() : b->atom1Id();
                        const Atom *otherAt = mol.atom(otherId);
                        if (otherAt && otherAt->position().x() < at.position().x() - 1.0) {
                            allRight = false;
                            break;
                        }
                    }
                }
                if (allRight) reverse = true;
            }

            if (reverse) {
                labelToDraw = ChemicalAbbreviationManager::instance().reversedLabel(rawLabel);
            } else if (at.labelType() == AtomLabelType::Element && at.customLabel().isEmpty() && at.element() != "C") {
                int hCount = mol.implicitHydrogens(at.id());
                if (hCount > 0) {
                    labelToDraw += "H";
                    if (hCount > 1) labelToDraw += QString::number(hCount);
                }
            }

            // Chemical typography: convert stoichiometry digits into subscripts
            labelToDraw = ChemicalAbbreviationManager::instance().formattedTypography(labelToDraw);

            QRect textRect = fm.boundingRect(labelToDraw);
            QRectF bgRect(p.x() - textRect.width() / 2.0 - 2, p.y() - textRect.height() / 2.0 - 1,
                          textRect.width() + 4, textRect.height() + 2);

            // Knockout background (preserve translucent highlights underneath if highlighted)
            if (!at.highlightColor().isValid() || at.highlightColor() == Qt::transparent) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(ThemeManager::instance().color(ColorToken::CanvasPage));
                painter->drawRect(bgRect);
            }

            // Text color
            QColor txtColor = (at.color() != Qt::black) ? at.color() : Qt::black;
            if (style.colorMode == AtomColorMode::CPK && at.labelType() == AtomLabelType::Element) {
                txtColor = PeriodicTable::instance().elementColor(at.element());
            }
            if (isSel) txtColor = QColor(0x00, 0x78, 0xd4);

            painter->setPen(txtColor);
            painter->drawText(bgRect, Qt::AlignCenter, labelToDraw);

            if (at.isotope() > 0) {
                QFont isotopeFont(style.fontFamily, std::max(5, style.fontSize - 3), QFont::Bold);
                painter->setFont(isotopeFont);
                painter->drawText(QPointF(bgRect.left() - 1, bgRect.top() + 4),
                                  QString::number(at.isotope()));
                painter->setFont(font);
            }

            // Formal charge superscript
            if (at.formalCharge() != 0) {
                QString chargeStr;
                if (at.formalCharge() == 1) chargeStr = "+";
                else if (at.formalCharge() == -1) chargeStr = "-";
                else if (at.formalCharge() > 1) chargeStr = QString("%1+").arg(at.formalCharge());
                else if (at.formalCharge() < -1) chargeStr = QString("%1-").arg(-at.formalCharge());

                QFont chFont(style.fontFamily, style.fontSize - 3, QFont::Bold);
                painter->setFont(chFont);
                painter->drawText(QPointF(bgRect.right() + 1, bgRect.top() + 4), chargeStr);
                painter->setFont(font);
            }
        }

        // Chiral stereolabel (R/S) indicator in ChemDraw blue italic font (Image 8 Parity)
        if (!at.stereoLabel().isEmpty()) {
            painter->save();
            QFont stereoFont("Helvetica", 9, QFont::Bold);
            stereoFont.setItalic(true);
            painter->setFont(stereoFont);
            painter->setPen(QColor(0x00, 0x50, 0xc8));
            painter->drawText(QPointF(p.x() + 9, p.y() - 8), at.stereoLabel());
            painter->restore();
        }
        if (at.atomMap() > 0) {
            painter->save();
            QFont mapFont(style.fontFamily, std::max(6, style.fontSize - 3), QFont::Bold);
            painter->setFont(mapFont);
            painter->setPen(QColor(0x70, 0x30, 0xA0));
            painter->drawText(QPointF(p.x() + 9, p.y() + 15), QString::number(at.atomMap()));
            painter->restore();
        }
    }

    if (mol.stoichiometricCoefficient() > 1) {
        painter->save();
        QFont coefficientFont(style.fontFamily, style.fontSize + 1, QFont::Bold);
        painter->setFont(coefficientFont);
        painter->setPen(Qt::black);
        const QFontMetrics coefficientMetrics(coefficientFont);
        const QRectF bounds = mol.boundingRect();
        const QString coefficient = QString::number(mol.stoichiometricCoefficient());
        const double textWidth = coefficientMetrics.horizontalAdvance(coefficient);
        painter->drawText(QRectF(bounds.left() - textWidth - 8.0,
                                 bounds.center().y() - coefficientMetrics.height() / 2.0,
                                 textWidth, coefficientMetrics.height()),
                          Qt::AlignRight | Qt::AlignVCenter, coefficient);
        painter->restore();
    }
}

void ChemCanvas::renderReaction(QPainter *painter, const Reaction &rxn) {
    const auto &arrow = rxn.arrow();
    QPointF p1 = arrow.start();
    QPointF p2 = arrow.end();
    QPointF v = p2 - p1;
    double len = std::hypot(v.x(), v.y());
    if (len < 5.0) return;

    QPointF u = v / len;
    QPointF perp(-u.y(), u.x());

    QPen pen(Qt::black, 1.8);
    painter->setPen(pen);

    if (arrow.type() == ReactionArrowType::Forward) {
        painter->drawLine(p1, p2);
        // Arrow head
        QPolygonF head;
        head << p2 << (p2 - u * 12.0 + perp * 5.0) << (p2 - u * 12.0 - perp * 5.0);
        painter->setBrush(Qt::black);
        painter->drawPolygon(head);
    } else if (arrow.type() == ReactionArrowType::Equilibrium) {
        painter->drawLine(p1 + perp * 3.0, p2 + perp * 3.0);
        painter->drawLine(p1 - perp * 3.0, p2 - perp * 3.0);
        // Top harpoon pointing right
        painter->drawLine(p2 + perp * 3.0, p2 + perp * 3.0 - u * 8.0 + perp * 4.0);
        // Bottom harpoon pointing left
        painter->drawLine(p1 - perp * 3.0, p1 - perp * 3.0 + u * 8.0 - perp * 4.0);
    } else if (arrow.type() == ReactionArrowType::Resonance) {
        painter->drawLine(p1, p2);
        // Double-headed arrows
        QPolygonF h1, h2;
        h1 << p2 << (p2 - u * 10.0 + perp * 4.0) << (p2 - u * 10.0 - perp * 4.0);
        h2 << p1 << (p1 + u * 10.0 + perp * 4.0) << (p1 + u * 10.0 - perp * 4.0);
        painter->setBrush(Qt::black);
        painter->drawPolygon(h1);
        painter->drawPolygon(h2);
    } else if (arrow.type() == ReactionArrowType::Retrosynthetic) {
        // Broad hollow arrow
        painter->drawLine(p1 + perp * 4.0, p2 - u * 12.0 + perp * 4.0);
        painter->drawLine(p1 - perp * 4.0, p2 - u * 12.0 - perp * 4.0);
        QPolygonF broadHead;
        broadHead << p2 << (p2 - u * 14.0 + perp * 10.0) << (p2 - u * 12.0 + perp * 4.0)
                  << (p2 - u * 12.0 - perp * 4.0) << (p2 - u * 14.0 - perp * 10.0);
        painter->setBrush(Qt::white);
        painter->drawPolygon(broadHead);
    } else if (arrow.type() == ReactionArrowType::Reversible) {
        painter->drawLine(p1 + perp * 3.5, p2 + perp * 3.5);
        painter->drawLine(p1 - perp * 3.5, p2 - perp * 3.5);
        QPolygonF h1, h2;
        h1 << (p2 + perp * 3.5) << (p2 + perp * 3.5 - u * 8.0 + perp * 4.0) << (p2 + perp * 3.5 - u * 8.0 - perp * 4.0);
        h2 << (p1 - perp * 3.5) << (p1 - perp * 3.5 + u * 8.0 + perp * 4.0) << (p1 - perp * 3.5 + u * 8.0 - perp * 4.0);
        painter->setBrush(Qt::black);
        painter->drawPolygon(h1);
        painter->drawPolygon(h2);
    } else if (arrow.type() == ReactionArrowType::NoReaction) {
        painter->drawLine(p1, p2);
        QPolygonF head;
        head << p2 << (p2 - u * 12.0 + perp * 5.0) << (p2 - u * 12.0 - perp * 5.0);
        painter->setBrush(Qt::black);
        painter->drawPolygon(head);
        // Red cross slash
        QPointF mid = (p1 + p2) / 2.0;
        painter->setPen(QPen(QColor(0xd9, 0x53, 0x4f), 2.2, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(mid - u * 8.0 - perp * 8.0, mid + u * 8.0 + perp * 8.0);
        painter->drawLine(mid - u * 8.0 + perp * 8.0, mid + u * 8.0 - perp * 8.0);
    } else if (arrow.type() == ReactionArrowType::CurvedArc) {
        QPainterPath arc;
        arc.moveTo(p1);
        QPointF mid = (p1 + p2) / 2.0 + perp * (len * 0.25);
        arc.quadTo(mid, p2);
        painter->drawPath(arc);
        QPointF vHead = p2 - mid;
        double hLen = std::hypot(vHead.x(), vHead.y());
        if (hLen > 1.0) {
            QPointF uh = vHead / hLen;
            QPointF perph(-uh.y(), uh.x());
            QPolygonF head;
            head << p2 << (p2 - uh * 10.0 + perph * 4.0) << (p2 - uh * 10.0 - perph * 4.0);
            painter->setBrush(Qt::black);
            painter->drawPolygon(head);
        }
    }

    // Render conditions text
    QFont font("Helvetica", 9);
    painter->setFont(font);
    if (!arrow.conditionsAbove().isEmpty()) {
        QPointF mid = (p1 + p2) / 2.0;
        painter->drawText(QRectF(mid.x() - 60, mid.y() - 20, 120, 16), Qt::AlignCenter, arrow.conditionsAbove());
    }
    if (!arrow.conditionsBelow().isEmpty()) {
        QPointF mid = (p1 + p2) / 2.0;
        painter->drawText(QRectF(mid.x() - 60, mid.y() + 6, 120, 16), Qt::AlignCenter, arrow.conditionsBelow());
    }
}

void ChemCanvas::renderGraphicObject(QPainter *painter, const GraphicObject &g) {
    if (g.type() == GraphicObjectType::Text) {
        QTextDocument document;
        setTextDocumentFromObject(document, g);
        document.setDefaultStyleSheet(QStringLiteral(
            "body { color: %1; font-family: '%2'; font-size: %3pt; }")
            .arg(g.color().name(), g.fontFamily()).arg(g.fontSize()));
        QTextOption option = document.defaultTextOption();
        option.setAlignment(static_cast<Qt::Alignment>(g.textAlignment()));
        document.setDefaultTextOption(option);
        document.setTextWidth(220.0);
        painter->save();
        painter->translate(g.position());
        document.drawContents(painter, QRectF(0, 0, 220.0, document.size().height()));
        painter->restore();
    } else if (g.type() == GraphicObjectType::Bracket) {
        QRectF r = g.rect();
        painter->setPen(QPen(Qt::black, 1.4));
        painter->setBrush(Qt::NoBrush);

        double arm = 12.0;
        if (g.bracketType() == BracketType::Square || g.bracketType() == BracketType::Polymer) {
            // Left bracket [
            painter->drawLine(QPointF(r.left() + arm, r.top()), QPointF(r.left(), r.top()));
            painter->drawLine(QPointF(r.left(), r.top()), QPointF(r.left(), r.bottom()));
            painter->drawLine(QPointF(r.left(), r.bottom()), QPointF(r.left() + arm, r.bottom()));

            // Right bracket ]
            painter->drawLine(QPointF(r.right() - arm, r.top()), QPointF(r.right(), r.top()));
            painter->drawLine(QPointF(r.right(), r.top()), QPointF(r.right(), r.bottom()));
            painter->drawLine(QPointF(r.right(), r.bottom()), QPointF(r.right() - arm, r.bottom()));
        } else if (g.bracketType() == BracketType::Round) {
            QPainterPath leftP;
            leftP.moveTo(QPointF(r.left() + arm, r.top()));
            leftP.quadTo(QPointF(r.left() - arm * 0.5, (r.top() + r.bottom()) / 2.0), QPointF(r.left() + arm, r.bottom()));
            painter->drawPath(leftP);

            QPainterPath rightP;
            rightP.moveTo(QPointF(r.right() - arm, r.top()));
            rightP.quadTo(QPointF(r.right() + arm * 0.5, (r.top() + r.bottom()) / 2.0), QPointF(r.right() - arm, r.bottom()));
            painter->drawPath(rightP);
        } else if (g.bracketType() == BracketType::Curly) {
            QFont font("Helvetica", std::max(12, static_cast<int>(r.height() * 0.8)));
            painter->setFont(font);
            painter->drawText(QRectF(r.left() - 10, r.top(), 20, r.height()), Qt::AlignVCenter | Qt::AlignLeft, "{");
            painter->drawText(QRectF(r.right() - 10, r.top(), 20, r.height()), Qt::AlignVCenter | Qt::AlignRight, "}");
        } else if (g.bracketType() == BracketType::TransitionState) {
            painter->drawLine(QPointF(r.left() + arm, r.top()), QPointF(r.left(), r.top()));
            painter->drawLine(QPointF(r.left(), r.top()), QPointF(r.left(), r.bottom()));
            painter->drawLine(QPointF(r.left(), r.bottom()), QPointF(r.left() + arm, r.bottom()));

            painter->drawLine(QPointF(r.right() - arm, r.top()), QPointF(r.right(), r.top()));
            painter->drawLine(QPointF(r.right(), r.top()), QPointF(r.right(), r.bottom()));
            painter->drawLine(QPointF(r.right(), r.bottom()), QPointF(r.right() - arm, r.bottom()));

            QFont font("Helvetica", 14, QFont::Bold);
            painter->setFont(font);
            painter->setPen(QColor(0xc0, 0x39, 0x2b));
            painter->drawText(QPointF(r.right() + 4, r.top() + 14), "‡");
        }

        // Subscript / superscript label
        if (!g.bracketLabel().isEmpty() && g.bracketType() != BracketType::TransitionState) {
            QFont font("Helvetica", 10, QFont::Bold);
            painter->setFont(font);
            painter->drawText(QPointF(r.right() + 4, r.bottom() + 4), g.bracketLabel());
        }
    } else if (g.type() == GraphicObjectType::Shape) {
        QRectF r = g.rect();
        painter->setPen(QPen(g.color().isValid() ? g.color() : Qt::black, g.strokeWidth() > 0 ? g.strokeWidth() : 1.5));
        painter->setBrush(g.fillColor().isValid() ? g.fillColor() : Qt::NoBrush);
        if (g.shapeType() == ShapeType::Rectangle) {
            painter->drawRect(r);
        } else if (g.shapeType() == ShapeType::RoundedRect) {
            painter->drawRoundedRect(r, 6, 6);
        } else if (g.shapeType() == ShapeType::Ellipse) {
            painter->drawEllipse(r);
        } else if (g.shapeType() == ShapeType::Line) {
            painter->drawLine(r.topLeft(), r.bottomRight());
        } else if (g.shapeType() == ShapeType::Arc) {
            painter->drawArc(r, 0, 90 * 16);
        }
    } else if (g.type() == GraphicObjectType::CurvedArrow) {
        QPainterPath path;
        path.moveTo(g.position());
        path.cubicTo(g.controlPoint1(), g.controlPoint2(), g.endPoint());

        painter->setPen(QPen(QColor(0xd9, 0x53, 0x4f), 1.6)); // Red electron flow
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(path);

        // Arrow head at end point
        QPointF v = g.endPoint() - g.controlPoint2();
        double d = std::hypot(v.x(), v.y());
        if (d > 1.0) {
            QPointF u = v / d;
            QPointF perp(-u.y(), u.x());
            if (g.singleBarb()) {
                // 1-electron radical fishhook arrow (single barb)
                painter->drawLine(g.endPoint(), g.endPoint() - u * 8.0 + perp * 4.5);
            } else {
                // 2-electron arrow: full arrowhead
                QPolygonF head;
                head << g.endPoint() << (g.endPoint() - u * 8.0 + perp * 4.0) << (g.endPoint() - u * 8.0 - perp * 4.0);
                painter->setBrush(QColor(0xd9, 0x53, 0x4f));
                painter->drawPolygon(head);
            }
        }
    } else if (g.type() == GraphicObjectType::TLCPlate) {
        QRectF r(g.position(), g.rect().size());

        // Plate surface (fluorescent green under UV, or clean silica gel white)
        painter->setPen(QPen(Qt::black, 1.2));
        painter->setBrush(g.tlcUvMode() ? QColor(0x27, 0xae, 0x60, 200) : QColor(0xfc, 0xfc, 0xfc));
        painter->drawRoundedRect(r, 4, 4);

        // Origin line
        double origY = r.bottom() - g.tlcOrigin();
        painter->setPen(QPen(QColor(0x95, 0xa5, 0xa6), 1, Qt::DashLine));
        painter->drawLine(QPointF(r.left() + 10, origY), QPointF(r.right() - 10, origY));

        // Solvent front line
        double frontY = r.bottom() - g.tlcSolventFront();
        painter->setPen(QPen(QColor(0x95, 0xa5, 0xa6), 1, Qt::DashLine));
        painter->drawLine(QPointF(r.left() + 10, frontY), QPointF(r.right() - 10, frontY));

        // Lanes and spots
        double usableHeight = origY - frontY;
        int lanes = std::max(1, g.tlcLanes());
        double laneWidth = (r.width() - 20) / (lanes + 1);

        for (const auto &spot : g.tlcSpots()) {
            double spotX = r.left() + 10 + spot.lane * laneWidth;
            double spotY = origY - spot.rf * usableHeight;

            painter->setPen(Qt::NoPen);
            QColor sc = spot.color;
            if (g.tlcUvMode()) sc = QColor(0x20, 0x20, 0x20, 220); // UV dark quenching spot
            painter->setBrush(sc);
            painter->drawEllipse(QPointF(spotX, spotY), spot.width * 0.5, spot.height * 0.5);
        }

        // Plate label
        QFont font("Helvetica", 8);
        painter->setFont(font);
        painter->setPen(Qt::darkGray);
        painter->drawText(QPointF(r.left() + 12, frontY - 4), "Solvent Front");
        painter->drawText(QPointF(r.left() + 12, origY + 12), "Origin");
    } else if (g.type() == GraphicObjectType::PlasmidMap) {
        QPointF c = g.position();
        double rad = g.plasmidRadius();
        int totalBp = g.plasmidTotalBp();

        // Plasmid double ring
        painter->setPen(QPen(QColor(0x34, 0x49, 0x5e), 3.0));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(c, rad, rad);

        // Features as colored arcs
        for (const auto &feat : g.plasmidFeatures()) {
            double startAngle = (static_cast<double>(feat.startBp) / totalBp) * 360.0;
            double sweep = (static_cast<double>(feat.endBp - feat.startBp) / totalBp) * 360.0;

            painter->setPen(QPen(feat.color, 7.0, Qt::SolidLine, Qt::FlatCap));
            painter->drawArc(QRectF(c.x() - rad, c.y() - rad, rad * 2, rad * 2),
                             static_cast<int>(startAngle * 16), static_cast<int>(sweep * 16));

            // Feature label
            double midAngle = qDegreesToRadians(startAngle + sweep * 0.5);
            QPointF lblPos = c + QPointF(std::cos(midAngle) * (rad + 20), -std::sin(midAngle) * (rad + 20));
            QFont fFont("Helvetica", 8, QFont::Bold);
            painter->setFont(fFont);
            painter->setPen(feat.color.darker(130));
            painter->drawText(QRectF(lblPos.x() - 35, lblPos.y() - 8, 70, 16), Qt::AlignCenter, feat.name);
        }

        // Center plasmid title
        QFont cFont("Helvetica", 9, QFont::Bold);
        painter->setFont(cFont);
        painter->setPen(Qt::black);
        painter->drawText(QRectF(c.x() - 40, c.y() - 10, 80, 20), Qt::AlignCenter, QString("%1 bp").arg(totalBp));
    } else if (g.type() == GraphicObjectType::Orbital) {
        OrbitalEngine::renderOrbital2D(painter, g.position(), g.orbitalType(),
                                       g.orbitalSize(), g.orbitalAngle(),
                                       g.orbitalPosColor(), g.orbitalNegColor(),
                                       g.showNodalPlane(), g.is3D());
    } else if (g.type() == GraphicObjectType::TransitionState) {
        // Transition State annotation [ ... ]‡
        QRectF r = g.rect().isEmpty() ? QRectF(g.position().x() - 40, g.position().y() - 30, 80, 60) : g.rect();
        painter->setPen(QPen(Qt::black, 1.4));
        painter->setBrush(Qt::NoBrush);

        // Left bracket [
        painter->drawLine(r.topLeft() + QPointF(10, 0), r.topLeft());
        painter->drawLine(r.topLeft(), r.bottomLeft());
        painter->drawLine(r.bottomLeft(), r.bottomLeft() + QPointF(10, 0));

        // Right bracket ]
        painter->drawLine(r.topRight() - QPointF(10, 0), r.topRight());
        painter->drawLine(r.topRight(), r.bottomRight());
        painter->drawLine(r.bottomRight(), r.bottomRight() - QPointF(10, 0));

        // Double-dagger symbol ‡ at top right
        QFont font("Helvetica", 14, QFont::Bold);
        painter->setFont(font);
        painter->setPen(QColor(0xc0, 0x39, 0x2b)); // Crimson double-dagger
        painter->drawText(QPointF(r.right() + 4, r.top() + 10), "‡");
    } else if (g.type() == GraphicObjectType::LonePair) {
        // Lone pair electron dots (:) on heteroatom
        painter->save();
        painter->translate(g.position());
        painter->rotate(g.orbitalAngle());
        painter->setBrush(Qt::black);
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(QPointF(-3.5, 0), 2.2, 2.2);
        painter->drawEllipse(QPointF(3.5, 0), 2.2, 2.2);
        painter->restore();
    } else if (g.type() == GraphicObjectType::ReactionPlus) {
        // Reaction scheme plus sign (+)
        QFont font("Helvetica", 18, QFont::Bold);
        painter->setFont(font);
        painter->setPen(Qt::black);
        painter->drawText(QRectF(g.position().x() - 15, g.position().y() - 15, 30, 30), Qt::AlignCenter, "+");
    } else if (g.type() == GraphicObjectType::MassFragmentation) {
        QPointF p1 = g.fragStart();
        QPointF p2 = g.fragEnd();
        QLineF line(p1, p2);
        if (line.length() >= 1.0) {
            QPen cutPen(QColor(0xd9, 0x53, 0x4f), 1.6, Qt::DashLine);
            painter->setPen(cutPen);
            painter->drawLine(p1, p2);

            QPointF u = (p2 - p1) / line.length();
            QPointF perp(-u.y(), u.x());
            painter->setPen(QPen(QColor(0xd9, 0x53, 0x4f), 1.8));
            painter->drawLine(p1 - perp * 6, p1 + perp * 6);
            painter->drawLine(p2 - perp * 6, p2 + perp * 6);

            QFont font("Helvetica", 9, QFont::Bold);
            painter->setFont(font);
            painter->setPen(QColor(0x2c, 0x3e, 0x50));

            QString l1 = QString("%1\nm/z %2").arg(g.fragFormula1()).arg(g.fragMass1(), 0, 'f', 2);
            QString l2 = QString("%1\nm/z %2").arg(g.fragFormula2()).arg(g.fragMass2(), 0, 'f', 2);

            QPointF mid = (p1 + p2) * 0.5;
            painter->drawText(QRectF(mid.x() - perp.x() * 25 - 60, mid.y() - perp.y() * 25 - 15, 120, 30),
                              Qt::AlignCenter, l1);
            if (!g.fragFormula2().isEmpty() || g.fragMass2() > 0) {
                painter->drawText(QRectF(mid.x() + perp.x() * 25 - 60, mid.y() + perp.y() * 25 - 15, 120, 30),
                                  Qt::AlignCenter, l2);
            }
        }
    } else if (g.type() == GraphicObjectType::PenCurve) {
        if (g.penPoints().size() > 1) {
            const QPolygonF &points = g.penPoints();
            const QColor curveColor = g.color().isValid() ? g.color() : QColor(Qt::black);
            const Qt::PenStyle penStyle = g.curveDashed() ? Qt::DashLine : Qt::SolidLine;
            painter->setPen(QPen(curveColor, g.strokeWidth() > 0.0 ? g.strokeWidth() : 1.8,
                                 penStyle, Qt::RoundCap, Qt::RoundJoin));

            QPainterPath path;
            path.moveTo(points.first());
            for (int i = 1; i < points.size(); ++i) path.lineTo(points.at(i));
            if (g.curveClosed() || g.curveFilled()) path.closeSubpath();
            if (g.curveFilled()) {
                QColor fill = curveColor;
                fill.setAlpha(70);
                painter->setBrush(fill);
            } else {
                painter->setBrush(Qt::NoBrush);
            }
            painter->drawPath(path);

            auto drawArrowHead = [painter, &points, &curveColor](bool atStart) {
                const QPointF tip = atStart ? points.first() : points.last();
                const QPointF neighbor = atStart ? points.at(1) : points.at(points.size() - 2);
                QPointF direction = tip - neighbor;
                const double length = std::hypot(direction.x(), direction.y());
                if (length < 1.0) return;
                direction /= length;
                const QPointF perpendicular(-direction.y(), direction.x());
                QPolygonF head;
                head << tip << (tip - direction * 9.0 + perpendicular * 4.0)
                     << (tip - direction * 9.0 - perpendicular * 4.0);
                painter->setPen(Qt::NoPen);
                painter->setBrush(curveColor);
                painter->drawPolygon(head);
            };
            if (g.curveArrowAtStart()) drawArrowHead(true);
            if (g.curveArrowAtEnd()) drawArrowHead(false);
        }
    } else if (g.type() == GraphicObjectType::MonomerSequence) {
        QPointF pos = g.position();
        double curX = pos.x();
        double radius = 12.0;
        double spacing = 28.0;
        QFont font("Helvetica", 9, QFont::Bold);
        painter->setFont(font);

        // Terminal H- (Image 9)
        painter->setPen(QColor(0x7f, 0x8c, 0x8d));
        painter->drawText(QPointF(curX - 22, pos.y() + 4), "H-");

        // Connecting backbone line behind beads
        if (g.monomers().size() > 1) {
            painter->setPen(QPen(QColor(0x7f, 0x8c, 0x8d), 1.8));
            painter->drawLine(QPointF(curX, pos.y()), QPointF(curX + (g.monomers().size() - 1) * spacing, pos.y()));
        }

        for (int i = 0; i < g.monomers().size(); ++i) {
            QString mCode = g.monomers()[i];
            QPointF bPos(curX + i * spacing, pos.y());
            QRectF beadRect(bPos.x() - radius, bPos.y() - radius, radius * 2.0, radius * 2.0);

            QColor col = BiopolymerEngine::instance().getMonomerColor(mCode);
            painter->setBrush(col);
            painter->setPen(QPen(Qt::white, 1.4));
            painter->drawEllipse(beadRect);

            painter->setPen(Qt::white);
            painter->drawText(beadRect, Qt::AlignCenter, mCode);
        }

        // Terminal -OH
        double endX = curX + (g.monomers().size() - 1) * spacing;
        painter->setPen(QColor(0x7f, 0x8c, 0x8d));
        painter->drawText(QPointF(endX + 16, pos.y() + 4), "-OH");
    } else if (g.type() == GraphicObjectType::QueryAnnotation) {
        painter->setPen(QPen(QColor(0x9b, 0x59, 0xb6), 1.5));
        painter->setBrush(QColor(0xf4, 0xec, 0xf7));
        painter->drawEllipse(g.position(), 11, 11);
        QFont font("Helvetica", 10, QFont::Bold);
        painter->setFont(font);
        painter->setPen(QColor(0x8e, 0x44, 0xad));
        painter->drawText(QRectF(g.position().x() - 11, g.position().y() - 11, 22, 22), Qt::AlignCenter, g.querySymbol());
    }
}

void ChemCanvas::renderSelectionBox(QPainter *painter) {
    if (m_selectedAtomIds.isEmpty() && m_selectedBondIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;
    if (m_selectedAtomIds.size() <= 1 && m_selectedBondIds.isEmpty() && m_selectedGraphicIds.isEmpty()) return;

    QRectF bounds = selectionBoundingRect();
    if (bounds.isEmpty()) return;

    painter->save();

    // 1. Selection bounding box (dashed blue)
    painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.0, Qt::DashLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(bounds);

    // 2. 8 resize handles
    auto drawHandle = [painter](const QPointF &p) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.2));
        painter->setBrush(Qt::white);
        painter->drawRect(QRectF(p.x() - 3.5, p.y() - 3.5, 7.0, 7.0));
    };

    QPointF tl = bounds.topLeft();
    QPointF tc((bounds.left() + bounds.right()) / 2.0, bounds.top());
    QPointF tr = bounds.topRight();
    QPointF rc(bounds.right(), (bounds.top() + bounds.bottom()) / 2.0);
    QPointF br = bounds.bottomRight();
    QPointF bc((bounds.left() + bounds.right()) / 2.0, bounds.bottom());
    QPointF bl = bounds.bottomLeft();
    QPointF lc(bounds.left(), (bounds.top() + bounds.bottom()) / 2.0);

    drawHandle(tl);
    drawHandle(tc);
    drawHandle(tr);
    drawHandle(rc);
    drawHandle(br);
    drawHandle(bc);
    drawHandle(bl);
    drawHandle(lc);

    // 3. Rotation stem & circle handle
    QPointF rotHandle(tc.x(), tc.y() - 20.0);
    painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.2));
    painter->drawLine(tc, rotHandle);
    painter->setBrush(QColor(0x00, 0x78, 0xd4));
    painter->drawEllipse(rotHandle, 4.5, 4.5);

    // 4. Selectable Pivot Crosshair
    QPointF piv = pivotPoint();
    painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.2));
    painter->setBrush(QColor(0xff, 0xff, 0xff, 220));
    painter->drawEllipse(piv, 5.5, 5.5);
    painter->drawLine(QPointF(piv.x() - 4.0, piv.y()), QPointF(piv.x() + 4.0, piv.y()));
    painter->drawLine(QPointF(piv.x(), piv.y() - 4.0), QPointF(piv.x(), piv.y() + 4.0));

    // 5. Active Smart Alignment Guides
    if (!m_activeSmartGuides.isEmpty()) {
        painter->setPen(QPen(QColor(0x00, 0xa2, 0xed), 1.2, Qt::DashLine));
        for (const auto &line : m_activeSmartGuides) {
            painter->drawLine(line);
        }
    }

    painter->restore();
}

void ChemCanvas::renderInteractivePreview(QPainter *painter) {
    if (m_isPolygonLassoActive && !m_polygonLassoPoints.isEmpty()) {
        painter->save();
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.2, Qt::DashLine));
        for (int i = 0; i < m_polygonLassoPoints.size() - 1; ++i) {
            painter->drawLine(m_polygonLassoPoints[i], m_polygonLassoPoints[i + 1]);
        }
        painter->drawLine(m_polygonLassoPoints.last(), m_dragCurrentScenePos);
        painter->setBrush(QColor(0x00, 0x78, 0xd4));
        for (const auto &pt : m_polygonLassoPoints) {
            painter->drawEllipse(pt, 2.5, 2.5);
        }
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(0x28, 0xa7, 0x45), 1.5));
        painter->drawEllipse(m_polygonLassoPoints.first(), 7.0, 7.0);
        painter->restore();
    }

    if (!m_isDragging) return;

    if (m_currentTool == CanvasTool::SelectMarquee && !m_marqueeRect.isNull()) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.0, Qt::DashLine));
        painter->setBrush(QColor(0x00, 0x78, 0xd4, 40));
        painter->drawRect(m_marqueeRect);
    } else if (m_currentTool == CanvasTool::SelectLasso && m_lassoPolygon.size() > 1) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.0, Qt::DashLine));
        painter->setBrush(QColor(0x00, 0x78, 0xd4, 40));
        painter->drawPolygon(m_lassoPolygon);
    } else if (isBondTool(m_currentTool)) {
        QPointF p1 = m_dragStartScenePos;
        if (m_dragStartAtomId != 0) {
            Atom *at = nullptr;
            if (m_dragStartMolId != 0) {
                Molecule *m = m_document.molecule(m_dragStartMolId);
                if (m) at = m->atom(m_dragStartAtomId);
            }
            if (!at) at = m_document.findAtom(m_dragStartAtomId);
            if (at) p1 = at->position();
        }
        QPointF p2 = snapPoint(m_dragCurrentScenePos, p1, true);

        // Fixed length and angle snapping visual guides
        if (m_fixedLengths) {
            double r = m_document.style().standardBondLength;
            painter->save();
            painter->setPen(QPen(QColor(0x00, 0x78, 0xd4, 60), 1.0, Qt::DotLine));
            painter->setBrush(Qt::NoBrush);
            painter->drawEllipse(p1, r, r);

            if (m_fixedAngles) {
                painter->setPen(QPen(QColor(0x00, 0x78, 0xd4, 80), 0.8, Qt::DotLine));
                QPointF diff = p2 - p1;
                double len = std::hypot(diff.x(), diff.y());
                if (len > 1e-4) {
                    painter->drawLine(p1, p1 + (diff / len) * (r * 1.35));
                }
            }
            painter->restore();
        }

        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.5, Qt::DashLine));
        painter->drawLine(p1, p2);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0x00, 0x78, 0xd4));
        painter->drawEllipse(p2, 3, 3);
    } else if (m_currentTool == CanvasTool::AcyclicChain) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.5, Qt::DashLine));
        painter->drawLine(m_dragStartScenePos, m_dragCurrentScenePos);
    } else if (m_currentTool == CanvasTool::ReactionArrowForward || m_currentTool == CanvasTool::ReactionArrowEquilibrium ||
               m_currentTool == CanvasTool::ReactionArrowResonance || m_currentTool == CanvasTool::ReactionArrowRetrosynthetic ||
               m_currentTool == CanvasTool::ReactionArrowReversible || m_currentTool == CanvasTool::ReactionArrowNoReaction ||
               m_currentTool == CanvasTool::ReactionArrowArc) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.8, Qt::DashLine));
        painter->drawLine(m_dragStartScenePos, m_dragCurrentScenePos);
        painter->setBrush(QColor(0x00, 0x78, 0xd4));
        painter->drawEllipse(m_dragCurrentScenePos, 3, 3);
    } else if (m_currentTool == CanvasTool::CurvedArrow || m_currentTool == CanvasTool::CurvedArrowFishhook) {
        QPainterPath arc;
        arc.moveTo(m_dragStartScenePos);
        QPointF mid = (m_dragStartScenePos + m_dragCurrentScenePos) / 2.0;
        QPointF normal(-(m_dragCurrentScenePos.y() - m_dragStartScenePos.y()) * 0.3, (m_dragCurrentScenePos.x() - m_dragStartScenePos.x()) * 0.3);
        arc.quadTo(mid + normal, m_dragCurrentScenePos);
        painter->setPen(QPen(QColor(0xd9, 0x53, 0x4f), 1.6, Qt::DashLine));
        painter->drawPath(arc);
    } else if (m_currentTool == CanvasTool::BracketSquare || m_currentTool == CanvasTool::BracketPolymer ||
               m_currentTool == CanvasTool::BracketRound || m_currentTool == CanvasTool::BracketCurly ||
               m_currentTool == CanvasTool::BracketTransitionState || m_currentTool == CanvasTool::BracketCharge) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.2, Qt::DashLine));
        painter->drawRect(QRectF(m_dragStartScenePos, m_dragCurrentScenePos).normalized());
    } else if (m_currentTool == CanvasTool::MassFragmentation && !m_liveFragCutLine.isNull()) {
        painter->setPen(QPen(QColor(0xd9, 0x53, 0x4f), 1.8, Qt::DashLine));
        painter->drawLine(m_liveFragCutLine);
    } else if (m_currentTool == CanvasTool::Pen && m_livePenPoints.size() > 1) {
        painter->setPen(QPen(Qt::black, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPolyline(m_livePenPoints);
    } else if (m_currentTool == CanvasTool::DrawingTool || m_currentTool == CanvasTool::ShapeRectangle ||
               m_currentTool == CanvasTool::ShapeRoundedRectangle) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.5, Qt::DashLine));
        painter->drawRect(QRectF(m_dragStartScenePos, m_dragCurrentScenePos).normalized());
    } else if (m_currentTool == CanvasTool::ShapeEllipse) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.5, Qt::DashLine));
        painter->drawEllipse(QRectF(m_dragStartScenePos, m_dragCurrentScenePos).normalized());
    } else if (m_currentTool == CanvasTool::ShapeLine || m_currentTool == CanvasTool::ShapeArc) {
        painter->setPen(QPen(QColor(0x00, 0x78, 0xd4), 1.5, Qt::DashLine));
        painter->drawLine(m_dragStartScenePos, m_dragCurrentScenePos);
    }
}

} // namespace MolForge
