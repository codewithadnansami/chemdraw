#pragma once

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QUndoStack>
#include "model/Document.h"

class QLineEdit;
class QTextEdit;
class QMimeData;

namespace MolForge {

enum class CanvasTool {
    // 36 ChemDraw Main Toolbar Tools
    SelectLasso = 1,
    StructurePerspective = 2,
    BondSingle = 3,
    BondMultiple = 4,
    BondDashed = 5,
    BondHashed = 6,
    BondHashedWedge = 7,
    BondBold = 8,
    BondWedge = 9,
    BondHollowWedge = 10,
    BondWavy = 11,
    SequenceTool = 12,
    AcyclicChain = 13,
    Ring3 = 14,
    Ring5 = 15,
    Ring7 = 16,
    RingChair1 = 17,
    RingChair = 17, // Compatibility alias
    RingCyclopentadiene = 18,
    SelectMarquee = 19,
    MassFragmentation = 20,
    Eraser = 21,
    Pen = 22,
    TextAnnotation = 23,
    ReactionArrowForward = 24,
    ArrowTool = 24, // Compatibility alias
    OrbitalTool = 25,
    DrawingTool = 26,
    BracketPolymer = 27,
    BracketTool = 27, // Compatibility alias
    ChemicalSymbols = 28,
    QueryTools = 29,
    TLCPlate = 30,
    AdvancedTool = 30, // Compatibility alias
    TemplatesTool = 31,
    Ring4 = 32,
    Ring6 = 33,
    Ring8 = 34,
    RingChair2 = 35,
    RingBenzene = 36,

    // Secondary / Specialized Tools
    Atom = 37,
    BondDouble = 38,
    BondTriple = 39,
    BondAromatic = 40,
    ChargePositive = 41,
    ChargeNegative = 42,
    ChargeRadical = 43,
    ChargeLonePair = 44,
    ReactionArrowEquilibrium = 45,
    ReactionArrowResonance = 46,
    ReactionArrowRetrosynthetic = 47,
    CurvedArrow = 48,
    BracketCharge = 49,
    PlasmidMap = 50,
    ShapeRectangle = 51,
    ShapeEllipse = 52,
    ShapeLine = 53,

    // ChemDraw Parity Variant Palette Tools
    BondDoubleCentered = 54,
    BondDoubleRing = 55,
    BondQuadruple = 56,
    BondDative = 57,
    BondDoubleEither = 58,
    BondAny = 59,
    BondSingleOrDouble = 60,
    BondSingleOrAromatic = 61,
    BondDoubleOrAromatic = 62,

    ReactionArrowReversible = 63,
    ReactionArrowNoReaction = 64,
    CurvedArrowFishhook = 65,
    ReactionArrowArc = 66,

    ShapeRoundedRectangle = 67,
    ShapeArc = 68,
    BracketSquare = 69,
    BracketRound = 70,
    BracketCurly = 71,
    BracketTransitionState = 72,

    SelectPolygonalLasso = 73,

    ChargeRadicalCation = 74,
    ChargeRadicalAnion = 75,

    SequenceAminoAcid = 76,
    SequenceDNA = 77,
    SequenceRNA = 78,
    SequenceHELM = 79,
    BioTemplateFlask = 80,
    BioTemplateBeaker = 81,
    BioTemplateCondenser = 82,
    BioTemplateCell = 83,
    BioTemplateMembrane = 84,
    BioTemplateAntibody = 85,
    BioTemplateReceptor = 86
};

enum class SelectionHandle {
    None,
    Rotate,
    Pivot,
    TopLeft,
    TopCenter,
    TopRight,
    RightCenter,
    BottomRight,
    BottomCenter,
    BottomLeft,
    LeftCenter
};

enum class CanvasWorkspaceMode {
    Structure,
    Draw
};

class ChemCanvas : public QGraphicsView {
    Q_OBJECT
public:
    explicit ChemCanvas(QWidget *parent = nullptr);

    Document* document() { return &m_document; }
    const Document* document() const { return &m_document; }

    QUndoStack* undoStack() { return &m_undoStack; }

    CanvasTool currentTool() const { return m_currentTool; }
    void setTool(CanvasTool tool);
    CanvasWorkspaceMode workspaceMode() const { return m_workspaceMode; }
    void setWorkspaceMode(CanvasWorkspaceMode mode);

    QString activeElement() const { return m_activeElement; }
    void setActiveElement(const QString &elem) { m_activeElement = elem; }

    double zoomLevel() const { return m_zoomLevel; }
    void setZoomLevel(double factor);
    void zoomIn();
    void zoomOut();
    void zoomFit();
    void zoomFitPage();
    void zoomFitDrawing();
    void ensureSceneEncompasses(const QRectF &rect);

    // Document operations
    void newDocument();
    bool loadFromFile(const QString &path);
    bool saveToFile(const QString &path);

    // Selection operations
    void selectAll();
    void clearSelection();
    void invertSelection();
    void selectMoleculeAt(uint64_t atomOrBondId);
    void selectAtom(uint64_t atomId, bool toggle = false);
    void selectBond(uint64_t bondId, bool toggle = false);
    void selectGraphic(uint64_t graphicId, bool toggle = false);
    bool setMoleculeVisible(uint64_t moleculeId, bool visible);
    bool setGraphicVisible(uint64_t graphicId, bool visible);
    void selectObjectsInPolygon(const QPolygonF &poly, bool addToSelection = false);
    Molecule selectedFragment() const;
    void changeSelectedAtomsElement(const QString &elem);

    void deleteSelection();
    void copySelection();
    void cutSelection();
    void paste();
    void duplicateSelection();
    void alignSelection(int alignmentType); // 0: Left, 1: Center, 2: Right, 3: Top, 4: Middle, 5: Bottom
    void distributeSelection(bool vertical);
    void flipSelection(bool vertical);
    void rotateSelection(double angleDegrees);
    void rotateSelectionAroundPivot(double angleDegrees, const QPointF &pivot);
    void scaleSelection(double sx, double sy, const QPointF &anchor);

    // Pivot manipulation
    QPointF pivotPoint() const;
    void setPivotPoint(const QPointF &pt);
    void resetPivotPoint();
    bool hasCustomPivot() const { return m_hasCustomPivot; }

    // Hit testing
    struct AtomHitResult {
        uint64_t atomId{0};
        uint64_t moleculeId{0};
        bool isValid() const { return atomId != 0 && moleculeId != 0; }
    };
    SelectionHandle hitTestHandles(const QPointF &scenePos) const;
    SelectionHandle activeHandle() const { return m_activeHandle; }
    SelectionHandle hoveredHandle() const { return m_hoveredHandle; }
    uint64_t hoveredAtomId() const { return m_hoveredAtomId; }
    uint64_t hoveredBondId() const { return m_hoveredBondId; }
    uint64_t hitTestAtom(const QPointF &scenePos, double radius = 12.0, uint64_t *outMolId = nullptr) const;
    AtomHitResult hitTestAtomResult(const QPointF &scenePos, double radius = 12.0) const;
    uint64_t hitTestBond(const QPointF &scenePos, double radius = 8.0) const;
    uint64_t hitTestGraphic(const QPointF &scenePos) const;
    void updateHoverForScenePos(const QPointF &scenePos);
    QPointF snapPoint(const QPointF &pos, const QPointF &origin = QPointF(0, 0), bool angleSnap = true) const;

    // Snapping & Grid controls
    bool fixedLengths() const { return m_fixedLengths; }
    void setFixedLengths(bool fixed);
    bool fixedAngles() const { return m_fixedAngles; }
    void setFixedAngles(bool fixed);
    bool snapToGrid() const { return m_snapToGrid; }
    void setSnapToGrid(bool snap);
    double gridSpacing() const { return m_gridSpacing; }
    void setGridSpacing(double spacing);
    double standardBondLength() const { return m_standardBondLength; }
    void setStandardBondLength(double len);

    const QList<QLineF>& activeSmartGuides() const { return m_activeSmartGuides; }

    // Paste annotations directly to canvas (ChemDraw Properties & Analysis window integration)
    void pasteAnnotation(const QString &text, const QString &title = "");

    bool isDarkMode() const { return m_isDarkMode; }
    void setDarkMode(bool dark);

    bool showChemicalWarnings() const { return m_showChemicalWarnings; }
    void setShowChemicalWarnings(bool show);
    bool showIupacAtomNumbers() const { return m_showIupacAtomNumbers; }
    void setShowIupacAtomNumbers(bool show);

    bool showRulers() const { return m_showRulers; }
    void setShowRulers(bool show);
    bool showCrosshairs() const { return m_showCrosshairs; }
    void setShowCrosshairs(bool show);
    bool autoRevertTools() const { return m_autoRevertTools; }
    void setAutoRevertTools(bool revert) { m_autoRevertTools = revert; }

    void paintSelectedColor(const QColor &color);
    void highlightSelected(const QColor &color);
    void clearHighlightSelected();
    void setProblemHighlight(uint64_t bondId, uint64_t atomId);
    void openBondPropertiesDialog(uint64_t bondId);
    void checkStructureQuality();
    void setSelectedBondThickness(double thickness);
    void setSelectedBondStyle(BondStyle style);
    void setSelectedTextFontFamily(const QString &family);
    void setSelectedTextFontSize(int pointSize);
    void setSelectedTextPlain();
    void setSelectedTextBold(bool bold);
    void setSelectedTextItalic(bool italic);
    void setSelectedTextUnderline(bool underline);
    void setSelectedTextAlignment(Qt::Alignment alignment);
    void setSelectedTextScript(bool superscript);
    void setSelectedTextFormulaSubscript();
    void setSelectedShapeFillColor(const QColor &color);
    void setSelectedShapeStrokeWidth(double width);
    void cleanUpStructure();

    void handleSequenceStamp(const QPointF &pos, const QString &type = "peptide");
    void handleTemplateStamp(const QPointF &pos, const QString &templateName = "Norbornane");
    bool handleDrop(const QPoint &dropViewPos, const QMimeData *mimeData);

    const QList<uint64_t>& selectedAtomIds() const { return m_selectedAtomIds; }
    const QList<uint64_t>& selectedBondIds() const { return m_selectedBondIds; }
    const QList<uint64_t>& selectedGraphicIds() const { return m_selectedGraphicIds; }
    QRectF selectionBoundingRect() const;

    // Refresh rendering from model
    void rebuildScene();

    // Inline Atom Label Editing (Milestone 3.2B)
    void openInlineLabelEditor(uint64_t atomId, const QString &initialText = QString());
    void openInlineGraphicTextEditor(uint64_t graphicId);
    void openInlineNewTextEditor(const QPointF &position);
    void commitInlineLabelEditor();
    void cancelInlineLabelEditor();
    bool isInlineLabelEditing() const { return m_editingAtomId != 0 || m_editingGraphicId != 0 || m_editingNewGraphic; }
    QLineEdit* inlineLabelEditor() const { return m_inlineLabelEditor; }
    QTextEdit* inlineGraphicTextEditor() const { return m_inlineGraphicTextEditor; }

    bool expandAbbreviation(uint64_t atomId);
    void expandSelectedAbbreviations();

signals:
    void documentModified();
    void selectionChanged(const QList<uint64_t> &atomIds, const QList<uint64_t> &bondIds);
    void toolChanged(CanvasTool newTool);
    void workspaceModeChanged(CanvasWorkspaceMode mode);
    void zoomChanged(double newZoom);
    void statusMessage(const QString &message);
    void mouseMovedCoordinates(const QPointF &scenePos);
    void mouseTrackingInfo(const QPointF &scenePos, const QPointF &delta, double angle, double dist);
    void selectionBoundsChanged(const QRectF &bounds);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    Document m_document;
    QUndoStack m_undoStack;
    QGraphicsScene *m_chemScene{nullptr};

    CanvasTool m_currentTool{CanvasTool::SelectMarquee};
    CanvasWorkspaceMode m_workspaceMode{CanvasWorkspaceMode::Structure};
    CanvasTool m_lastDrawingTool{CanvasTool::BondSingle};
    QString m_activeElement{"C"};
    double m_zoomLevel{1.0};
    bool m_initialPageFitDone{false};
    bool m_isDarkMode{false};
    bool m_showChemicalWarnings{true};
    bool m_showIupacAtomNumbers{false};

    // Interaction state
    bool m_isPanning{false};
    QPoint m_panStartPoint;
    bool m_isDragging{false};
    QPointF m_dragStartScenePos;
    QPointF m_dragCurrentScenePos;
    bool m_spaceBarPressed{false};

    // Selection state
    QList<uint64_t> m_selectedAtomIds;
    QList<uint64_t> m_selectedBondIds;
    QList<uint64_t> m_selectedGraphicIds;
    QPolygonF m_lassoPolygon;
    QRectF m_marqueeRect;
    bool m_isMarqueeSelecting{false};
    QMap<uint64_t, QPointF> m_dragStartAtomPositions;

    // Milestone 2 Advanced Manipulation & Handles
    SelectionHandle m_activeHandle{SelectionHandle::None};
    SelectionHandle m_hoveredHandle{SelectionHandle::None};
    QPointF m_pivotPoint;
    bool m_hasCustomPivot{false};
    bool m_isRotating{false};
    bool m_isScaling{false};
    bool m_isMovingPivot{false};
    QPointF m_scaleAnchor;
    QRectF m_origSelectionBounds;
    double m_startRotationAngle{0.0};
    QMap<uint64_t, QPointF> m_transformStartAtomPos;
    QMap<uint64_t, GraphicObject> m_transformStartGraphics;
    QList<QLineF> m_activeSmartGuides;

    // Snapping configuration
    bool m_fixedLengths{true};
    bool m_fixedAngles{true};
    bool m_snapToGrid{false};
    double m_gridSpacing{10.0};
    double m_standardBondLength{30.0};

    // Polygonal Lasso State
    QPolygonF m_polygonLassoPoints;
    bool m_isPolygonLassoActive{false};

    // Snapping & preview
    uint64_t m_hoveredAtomId{0};
    uint64_t m_hoveredBondId{0};
    uint64_t m_hoveredGraphicId{0};
    uint64_t m_dragStartAtomId{0};
    uint64_t m_dragStartMolId{0};
    uint64_t m_clickedBondId{0};

    // Helper functions
    double calculateSproutAngle(uint64_t atomId) const;
    void handleAtomToolClick(const QPointF &pos);
    void handleBondCreation(uint64_t startAtom, const QPointF &endPos, BondOrder order, BondStyle style, uint64_t startMolId = 0);
    void handleRingStamp(const QPointF &pos, int ringSize, bool aromatic = false);
    void handleChairRingStamp(const QPointF &pos, int form); // form 1 or 2
    void handleCyclopentadieneStamp(const QPointF &pos);
    void handleChainDrag(const QPointF &start, const QPointF &end);
    void handleReactionArrowDrag(const QPointF &start, const QPointF &end, ReactionArrowType type);
    void handleCurvedArrowDrag(const QPointF &start, const QPointF &end, bool singleBarb = false);
    void handleBracketCreation(const QRectF &rect, BracketType type);
    void handleShapeCreation(const QPointF &p1, const QPointF &p2, ShapeType type);
    void handleTlcStamp(const QPointF &pos);
    void handlePlasmidStamp(const QPointF &pos);
    void handleMassFragmentationCut(const QPointF &start, const QPointF &end);
    void handleOrbitalStamp(const QPointF &pos, uint64_t onAtomId, OrbitalType type = OrbitalType::P);
    void handleQueryStamp(const QPointF &pos, uint64_t onAtomId, uint64_t onBondId, const QString &symbol = "A");
    void handlePerspectiveDrag(const QPointF &start, const QPointF &current);

    void drawSceneObjects(QPainter *painter);
    void drawPageRulers(QPainter *painter, const QRectF &pageRect);
    void renderMolecule(QPainter *painter, const Molecule &mol);
    void renderReaction(QPainter *painter, const Reaction &rxn);
    void renderGraphicObject(QPainter *painter, const GraphicObject &obj);
    void renderSelectionBox(QPainter *painter);
    void renderInteractivePreview(QPainter *painter);

    // Live tool preview states
    QPolygonF m_livePenPoints;
    QLineF m_liveFragCutLine;
    bool m_isPerspectiveDragging{false};
    struct Coord3D { double x{0}, y{0}, z{0}; };
    QMap<uint64_t, Coord3D> m_perspective3DOrig;
    QPointF m_perspectiveCenter;

    // Diagnostics problem highlights (Image 4)
    uint64_t m_problemBondId{0};
    uint64_t m_problemAtomId{0};

    // Inline Atom Label Editor State
    void setupInlineEditor();
    void syncInlineGraphicTextStyle();
    void updateInlineEditorPosition();
    QLineEdit *m_inlineLabelEditor{nullptr};
    QTextEdit *m_inlineGraphicTextEditor{nullptr};
    uint64_t m_editingAtomId{0};
    uint64_t m_editingGraphicId{0};
    bool m_editingNewGraphic{false};
    QPointF m_newGraphicPosition;

    // Canvas Rulers & Crosshair Guides
    bool m_showRulers{true};
    bool m_showCrosshairs{false};
    bool m_autoRevertTools{false};
};

} // namespace MolForge
