#pragma once

#include <QString>
#include <QPointF>
#include <QRectF>
#include <QPolygonF>
#include <QStringList>
#include <QColor>
#include <QList>
#include <QJsonObject>
#include <cstdint>

namespace MolForge {

enum class GraphicObjectType {
    Text = 0,
    Bracket = 1,
    CurvedArrow = 2,
    Shape = 3,
    TLCPlate = 4,
    PlasmidMap = 5,
    Orbital = 6,
    MassFragmentation = 7,
    PenCurve = 8,
    MonomerSequence = 9,
    QueryAnnotation = 10,
    TransitionState = 11,
    LonePair = 12,
    ReactionPlus = 13
};

enum class OrbitalType {
    S = 0,
    P = 1,
    Px = 1,
    Py = 2,
    Pz = 3,
    HybridSp = 4,
    HybridSp2 = 5,
    HybridSp3 = 6,
    Dxy = 7,
    Dxz = 8,
    Dyz = 9,
    Dx2y2 = 10,
    Dz2 = 11,
    SigmaBonding = 12,
    SigmaAntibonding = 13,
    PiBonding = 14,
    PiAntibonding = 15,
    MolecularDiagram = 16
};

enum class BracketType {
    Square = 0,          // [ ]
    Round = 1,           // ( )
    Curly = 2,           // { }
    Polymer = 3,         // [ ]n
    TransitionState = 4  // [ ]‡
};

enum class ShapeType {
    Rectangle = 0,
    RoundedRect = 1,
    Ellipse = 2,
    Line = 3,
    Arc = 4
};

struct TLCSpot {
    int lane{0};
    double rf{0.5};            // 0.0 at origin line, 1.0 at solvent front
    double width{14.0};
    double height{10.0};
    QColor color{Qt::darkGray};
    double tailing{0.0};       // 0.0 to 1.0
    bool visibleUV254{true};
    bool visibleUV365{false};

    QJsonObject toJson() const;
    static TLCSpot fromJson(const QJsonObject &json);
};

struct PlasmidFeature {
    QString name;
    int startBp{0};
    int endBp{1000};
    QColor color{0x34, 0x98, 0xdb};
    bool clockwise{true};
    QString type{"CDS"}; // Promoter, CDS, Origin, Resistance, etc.

    QJsonObject toJson() const;
    static PlasmidFeature fromJson(const QJsonObject &json);
};

struct RestrictionSite {
    QString enzyme;
    int positionBp{0};

    QJsonObject toJson() const;
    static RestrictionSite fromJson(const QJsonObject &json);
};

class GraphicObject {
public:
    explicit GraphicObject(uint64_t id = 0, GraphicObjectType type = GraphicObjectType::Text);

    uint64_t id() const { return m_id; }
    void setId(uint64_t id) { m_id = id; }

    GraphicObjectType type() const { return m_type; }
    void setType(GraphicObjectType type) { m_type = type; }
    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

    QPointF position() const { return m_pos; }
    void setPosition(const QPointF &p) { m_pos = p; }

    QRectF rect() const { return m_rect; }
    void setRect(const QRectF &r) { m_rect = r; }

    // Text fields
    QString text() const { return m_text; }
    void setText(const QString &text) { m_text = text; m_richText.clear(); }
    QString richText() const { return m_richText; }
    void setRichText(const QString &html) { m_richText = html; }
    int textAlignment() const { return m_textAlignment; }
    void setTextAlignment(int alignment) { m_textAlignment = alignment; }

    int fontSize() const { return m_fontSize; }
    void setFontSize(int s) { m_fontSize = s; }

    QString fontFamily() const { return m_fontFamily; }
    void setFontFamily(const QString &family) { m_fontFamily = family; }

    bool isBold() const { return m_bold; }
    void setBold(bool b) { m_bold = b; }

    bool isItalic() const { return m_italic; }
    void setItalic(bool i) { m_italic = i; }

    bool isUnderline() const { return m_underline; }
    void setUnderline(bool underline) { m_underline = underline; }

    QColor color() const { return m_color; }
    void setColor(const QColor &c) { m_color = c; }

    // Bracket fields
    BracketType bracketType() const { return m_bracketType; }
    void setBracketType(BracketType t) { m_bracketType = t; }

    QString bracketLabel() const { return m_bracketLabel; }
    void setBracketLabel(const QString &lbl) { m_bracketLabel = lbl; }

    // Curved Arrow fields (electron-pushing)
    QPointF controlPoint1() const { return m_ctrl1; }
    void setControlPoint1(const QPointF &p) { m_ctrl1 = p; }

    QPointF controlPoint2() const { return m_ctrl2; }
    void setControlPoint2(const QPointF &p) { m_ctrl2 = p; }

    QPointF endPoint() const { return m_endPoint; }
    void setEndPoint(const QPointF &p) { m_endPoint = p; }

    bool singleBarb() const { return m_singleBarb; }
    void setSingleBarb(bool s) { m_singleBarb = s; }

    // Shape fields
    ShapeType shapeType() const { return m_shapeType; }
    void setShapeType(ShapeType t) { m_shapeType = t; }

    QColor fillColor() const { return m_fillColor; }
    void setFillColor(const QColor &c) { m_fillColor = c; }

    double strokeWidth() const { return m_strokeWidth; }
    void setStrokeWidth(double w) { m_strokeWidth = w; }

    // TLC Plate fields
    int tlcLanes() const { return m_tlcLanes; }
    void setTlcLanes(int lanes) { m_tlcLanes = lanes; }

    double tlcSolventFront() const { return m_tlcSolventFront; } // height from bottom
    void setTlcSolventFront(double sf) { m_tlcSolventFront = sf; }

    double tlcOrigin() const { return m_tlcOrigin; } // height from bottom
    void setTlcOrigin(double orig) { m_tlcOrigin = orig; }

    QList<TLCSpot> tlcSpots() const { return m_tlcSpots; }
    void setTlcSpots(const QList<TLCSpot> &spots) { m_tlcSpots = spots; }
    void addTlcSpot(const TLCSpot &spot) { m_tlcSpots.append(spot); }

    bool tlcUvMode() const { return m_tlcUvMode; }
    void setTlcUvMode(bool uv) { m_tlcUvMode = uv; }

    // Plasmid fields
    int plasmidTotalBp() const { return m_plasmidTotalBp; }
    void setPlasmidTotalBp(int bp) { m_plasmidTotalBp = bp; }

    double plasmidRadius() const { return m_plasmidRadius; }
    void setPlasmidRadius(double r) { m_plasmidRadius = r; }

    QList<PlasmidFeature> plasmidFeatures() const { return m_plasmidFeatures; }
    void addPlasmidFeature(const PlasmidFeature &feat) { m_plasmidFeatures.append(feat); }
    void setPlasmidFeatures(const QList<PlasmidFeature> &feats) { m_plasmidFeatures = feats; }

    QList<RestrictionSite> restrictionSites() const { return m_restrictionSites; }
    void addRestrictionSite(const RestrictionSite &site) { m_restrictionSites.append(site); }
    void setRestrictionSites(const QList<RestrictionSite> &sites) { m_restrictionSites = sites; }

    // Orbital fields
    OrbitalType orbitalType() const { return m_orbitalType; }
    void setOrbitalType(OrbitalType ot) { m_orbitalType = ot; }
    double orbitalAngle() const { return m_orbitalAngle; }
    void setOrbitalAngle(double deg) { m_orbitalAngle = deg; }
    double orbitalSize() const { return m_orbitalSize; }
    void setOrbitalSize(double s) { m_orbitalSize = s; }
    QColor orbitalPosColor() const { return m_orbitalPosColor; }
    void setOrbitalPosColor(const QColor &c) { m_orbitalPosColor = c; }
    QColor orbitalNegColor() const { return m_orbitalNegColor; }
    void setOrbitalNegColor(const QColor &c) { m_orbitalNegColor = c; }
    bool showNodalPlane() const { return m_showNodalPlane; }
    void setShowNodalPlane(bool np) { m_showNodalPlane = np; }
    QString orbitalLabel() const { return m_orbitalLabel; }
    void setOrbitalLabel(const QString &l) { m_orbitalLabel = l; }
    int electronCount() const { return m_electronCount; }
    void setElectronCount(int n) { m_electronCount = n; }
    bool is3D() const { return m_is3D; }
    void setIs3D(bool b) { m_is3D = b; }

    // Mass Fragmentation fields
    QPointF fragStart() const { return m_fragStart; }
    void setFragStart(const QPointF &p) { m_fragStart = p; }
    QPointF fragEnd() const { return m_fragEnd; }
    void setFragEnd(const QPointF &p) { m_fragEnd = p; }
    double fragMass1() const { return m_fragMass1; }
    void setFragMass1(double m) { m_fragMass1 = m; }
    double fragMass2() const { return m_fragMass2; }
    void setFragMass2(double m) { m_fragMass2 = m; }
    QString fragFormula1() const { return m_fragFormula1; }
    void setFragFormula1(const QString &f) { m_fragFormula1 = f; }
    QString fragFormula2() const { return m_fragFormula2; }
    void setFragFormula2(const QString &f) { m_fragFormula2 = f; }

    // Pen curve fields
    const QPolygonF& penPoints() const { return m_penPoints; }
    void setPenPoints(const QPolygonF &pts) { m_penPoints = pts; }
    void addPenPoint(const QPointF &pt) { m_penPoints.append(pt); }
    bool curveDashed() const { return m_curveDashed; }
    void setCurveDashed(bool dashed) { m_curveDashed = dashed; }
    bool curveClosed() const { return m_curveClosed; }
    void setCurveClosed(bool closed) { m_curveClosed = closed; }
    bool curveFilled() const { return m_curveFilled; }
    void setCurveFilled(bool filled) { m_curveFilled = filled; }
    bool curveArrowAtStart() const { return m_curveArrowAtStart; }
    void setCurveArrowAtStart(bool enabled) { m_curveArrowAtStart = enabled; }
    bool curveArrowAtEnd() const { return m_curveArrowAtEnd; }
    void setCurveArrowAtEnd(bool enabled) { m_curveArrowAtEnd = enabled; }

    // Monomer sequence fields
    QStringList monomers() const { return m_monomers; }
    void setMonomers(const QStringList &m) { m_monomers = m; }

    // Query annotation fields
    QString querySymbol() const { return m_querySymbol; }
    void setQuerySymbol(const QString &qs) { m_querySymbol = qs; }

    // Geometry transforms
    QRectF boundingRect() const;
    void translate(const QPointF &delta);
    double rotation() const { return m_rotation; }
    void setRotation(double r) { m_rotation = r; }

    // Serialization
    QJsonObject toJson() const;
    static GraphicObject fromJson(const QJsonObject &json);

private:
    uint64_t m_id{0};
    GraphicObjectType m_type{GraphicObjectType::Text};
    bool m_visible{true};
    QPointF m_pos{0, 0};
    QRectF m_rect{0, 0, 100, 100};
    double m_rotation{0.0};

    // Text
    QString m_text{"Label"};
    QString m_richText;
    int m_textAlignment{0};
    int m_fontSize{12};
    QString m_fontFamily{"Helvetica"};
    bool m_bold{false};
    bool m_italic{false};
    bool m_underline{false};
    QColor m_color{Qt::black};

    // Bracket
    BracketType m_bracketType{BracketType::Square};
    QString m_bracketLabel{"n"};

    // Curved Arrow
    QPointF m_ctrl1{20, -20};
    QPointF m_ctrl2{80, -20};
    QPointF m_endPoint{100, 0};
    bool m_singleBarb{false};

    // Shape
    ShapeType m_shapeType{ShapeType::Rectangle};
    QColor m_fillColor{Qt::transparent};
    double m_strokeWidth{1.5};

    // TLC Plate
    int m_tlcLanes{4};
    double m_tlcSolventFront{130.0};
    double m_tlcOrigin{20.0};
    QList<TLCSpot> m_tlcSpots;
    bool m_tlcUvMode{false};

    // Plasmid
    int m_plasmidTotalBp{4500};
    double m_plasmidRadius{80.0};
    QList<PlasmidFeature> m_plasmidFeatures;
    QList<RestrictionSite> m_restrictionSites;

    // Orbital
    OrbitalType m_orbitalType{OrbitalType::P};
    double m_orbitalAngle{0.0};
    double m_orbitalSize{22.0};
    QColor m_orbitalPosColor{QColor(0x34, 0x98, 0xdb)};
    QColor m_orbitalNegColor{QColor(0xf3, 0x9c, 0x12)};
    bool m_showNodalPlane{false};
    QString m_orbitalLabel;
    int m_electronCount{0};
    bool m_is3D{true};

    // Mass Fragmentation
    QPointF m_fragStart{0, 0};
    QPointF m_fragEnd{0, 0};
    double m_fragMass1{0.0};
    double m_fragMass2{0.0};
    QString m_fragFormula1;
    QString m_fragFormula2;

    // Pen
    QPolygonF m_penPoints;
    bool m_curveDashed{false};
    bool m_curveClosed{false};
    bool m_curveFilled{false};
    bool m_curveArrowAtStart{false};
    bool m_curveArrowAtEnd{false};

    // Monomer sequence
    QStringList m_monomers;

    // Query annotation
    QString m_querySymbol;
};

} // namespace MolForge
