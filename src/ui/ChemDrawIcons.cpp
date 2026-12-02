#include "ChemDrawIcons.h"
#include <cmath>

namespace MolForge {

QIcon ChemDrawIcons::getToolIcon(CanvasTool tool, bool hasFlyoutTriangle) {
    // Generate high-DPI 48x48 pixmap and set device pixel ratio to 2
    QPixmap pixmap = getToolPixmap(tool, 48, hasFlyoutTriangle);
    pixmap.setDevicePixelRatio(2.0);
    return QIcon(pixmap);
}

QPixmap ChemDrawIcons::getToolPixmap(CanvasTool tool, int size, bool hasFlyoutTriangle) {
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setRenderHint(QPainter::TextAntialiasing);

    double s = size / 24.0;
    auto pt = [s](double x, double y) { return QPointF(x * s, y * s); };
    auto val = [s](double v) { return v * s; };

    QPen pen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (tool) {
        // 1. Lasso
        case CanvasTool::SelectLasso: {
            p.save();
            p.setRenderHint(QPainter::Antialiasing);
            // Angled rope loop
            p.translate(pt(10.5, 10));
            p.rotate(-25);
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            p.drawEllipse(QPointF(0, 0), val(6.5), val(5.0));
            p.restore();
            // Knot
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawEllipse(pt(14, 13.5), val(1.6), val(1.6));
            // Dangling rope ends
            p.setPen(QPen(Qt::black, val(1.3), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(14.5, 14.5), pt(19.5, 19));
            p.drawLine(pt(14.5, 14.5), pt(16.5, 21));
            break;
        }

        // 2. Structure Perspective
        case CanvasTool::StructurePerspective: {
            // 3D tilted square / cube face in perspective
            QPolygonF quad;
            quad << pt(4, 13) << pt(14, 6) << pt(20, 10) << pt(10, 17);
            p.setBrush(QColor(0xe0, 0xe0, 0xe0, 120));
            p.drawPolygon(quad);
            p.setBrush(Qt::NoBrush);
            // Perspective depth lines
            p.drawLine(pt(4, 13), pt(4, 17));
            p.drawLine(pt(10, 17), pt(10, 21));
            p.drawLine(pt(20, 10), pt(20, 14));
            p.drawLine(pt(4, 17), pt(10, 21));
            p.drawLine(pt(10, 21), pt(20, 14));
            // Small curved rotation arrow indicator
            QPainterPath arc;
            arc.arcMoveTo(QRectF(pt(12, 3), pt(22, 13)), 45);
            arc.arcTo(QRectF(pt(12, 3), pt(22, 13)), 45, 90);
            p.setPen(QPen(QColor(0x00, 0x78, 0xd4), val(1.2)));
            p.drawPath(arc);
            break;
        }

        // 3. Solid Bond
        case CanvasTool::BondSingle: {
            p.setPen(QPen(Qt::black, val(1.8), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(19, 4));
            break;
        }

        // 4. Multiple Bond
        case CanvasTool::BondMultiple:
        case CanvasTool::BondDouble: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3, 16), pt(16, 3));
            p.drawLine(pt(7, 20), pt(20, 7));
            break;
        }

        case CanvasTool::BondTriple: {
            p.setPen(QPen(Qt::black, val(1.3), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(2, 15), pt(15, 2));
            p.drawLine(pt(5, 18), pt(18, 5));
            p.drawLine(pt(8, 21), pt(21, 8));
            break;
        }

        // 5. Dashed Bond
        case CanvasTool::BondDashed: {
            QPen dPen(Qt::black, val(1.8), Qt::DashLine, Qt::FlatCap);
            QList<qreal> pattern;
            pattern << 3 << 3;
            dPen.setDashPattern(pattern);
            p.setPen(dPen);
            p.drawLine(pt(4, 19), pt(19, 4));
            break;
        }

        // 6. Hashed Bond
        case CanvasTool::BondHashed: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            // Draw cross hashes perpendicular to diagonal
            for (int i = 0; i <= 6; ++i) {
                double t = i / 6.0;
                QPointF center = pt(4 + 15 * t, 19 - 15 * t);
                p.drawLine(center + pt(-2.8, -2.8), center + pt(2.8, 2.8));
            }
            break;
        }

        // 7. Hashed Wedged Bond
        case CanvasTool::BondHashedWedge: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            for (int i = 1; i <= 6; ++i) {
                double t = i / 6.0;
                QPointF center = pt(4 + 15 * t, 19 - 15 * t);
                double hw = 3.6 * t;
                p.drawLine(center + pt(-hw, -hw), center + pt(hw, hw));
            }
            break;
        }

        // 8. Bold Bond
        case CanvasTool::BondBold: {
            p.setPen(QPen(Qt::black, val(4.0), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(19, 4));
            break;
        }

        // 9. Wedged Bond
        case CanvasTool::BondWedge: {
            QPolygonF wedge;
            wedge << pt(4, 19) << pt(16, 3.5) << pt(20.5, 8);
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawPolygon(wedge);
            break;
        }

        // 10. Hollow Wedged Bond
        case CanvasTool::BondHollowWedge: {
            QPolygonF wedge;
            wedge << pt(4, 19) << pt(16, 3.5) << pt(20.5, 8);
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::white);
            p.drawPolygon(wedge);
            break;
        }

        // 11. Wavy Bond
        case CanvasTool::BondWavy: {
            QPainterPath wave;
            wave.moveTo(pt(4, 19));
            // 4 wave segments along diagonal
            wave.quadTo(pt(7, 18), pt(8, 15));
            wave.quadTo(pt(9, 12), pt(12, 13));
            wave.quadTo(pt(15, 14), pt(15, 10));
            wave.quadTo(pt(16, 7), pt(19, 4));
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawPath(wave);
            break;
        }

        // 12. Sequence Tool
        case CanvasTool::SequenceTool: {
            // ChemDraw Biopolymer / Monomer Sequence: A->A with connected nodes
            p.setPen(QPen(Qt::black, val(1.2)));
            p.drawRoundedRect(QRectF(pt(2, 6), pt(10, 16)), val(2), val(2));
            p.drawRoundedRect(QRectF(pt(13, 6), pt(21, 16)), val(2), val(2));
            QFont font("Helvetica", val(7), QFont::Bold);
            p.setFont(font);
            p.drawText(QRectF(pt(2, 6), pt(10, 16)), Qt::AlignCenter, "A");
            p.drawText(QRectF(pt(13, 6), pt(21, 16)), Qt::AlignCenter, "A");
            // Arrow connecting them
            p.drawLine(pt(10, 11), pt(13, 11));
            break;
        }

        // 13. Acyclic Chain
        case CanvasTool::AcyclicChain: {
            QPainterPath chain;
            chain.moveTo(pt(3, 16));
            chain.lineTo(pt(7, 8));
            chain.lineTo(pt(11, 16));
            chain.lineTo(pt(15, 8));
            chain.lineTo(pt(19, 16));
            p.setPen(QPen(Qt::black, val(1.8), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(chain);
            break;
        }

        // 14. Cyclopropane (3)
        case CanvasTool::Ring3: {
            QPolygonF tri;
            tri << pt(11.5, 4) << pt(3.5, 18.5) << pt(19.5, 18.5);
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(tri);
            break;
        }

        // 15. Cyclopentane (5)
        case CanvasTool::Ring5: {
            QPolygonF penta;
            for (int i = 0; i < 5; ++i) {
                double a = -M_PI / 2.0 + i * (2.0 * M_PI / 5.0);
                penta << pt(11.5 + 8.0 * std::cos(a), 12.0 + 8.0 * std::sin(a));
            }
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(penta);
            break;
        }

        // 16. Cycloheptane (7)
        case CanvasTool::Ring7: {
            QPolygonF hepta;
            for (int i = 0; i < 7; ++i) {
                double a = -M_PI / 2.0 + i * (2.0 * M_PI / 7.0);
                hepta << pt(11.5 + 8.5 * std::cos(a), 12.0 + 8.5 * std::sin(a));
            }
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(hepta);
            break;
        }

        // 17. Chair Cyclohexane 1
        case CanvasTool::RingChair1: {
            // Slanted chair conformer 1 (top-left to bottom-right)
            QPolygonF chair;
            chair << pt(4, 11) << pt(9, 7) << pt(16, 8) << pt(20, 13) << pt(15, 17) << pt(8, 16);
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(chair);
            break;
        }

        // 18. Cyclopentadiene
        case CanvasTool::RingCyclopentadiene: {
            QPolygonF penta;
            for (int i = 0; i < 5; ++i) {
                double a = -M_PI / 2.0 + i * (2.0 * M_PI / 5.0);
                penta << pt(11.5 + 8.0 * std::cos(a), 12.0 + 8.0 * std::sin(a));
            }
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(penta);
            // 2 double bonds inside
            p.drawLine(pt(5.5, 10.5), pt(6.5, 15.5));
            p.drawLine(pt(17.5, 10.5), pt(16.5, 15.5));
            break;
        }

        // 19. Marquee
        case CanvasTool::SelectMarquee: {
            // Dashed marquee box
            QPen mPen(Qt::black, val(1.2), Qt::CustomDashLine);
            mPen.setDashPattern(QList<qreal>() << 2.5 << 2.0);
            p.setPen(mPen);
            p.drawRect(QRectF(pt(3.5, 3.5), pt(19.5, 19.5)));
            // 4 corner selection handles
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawRect(QRectF(pt(2.5, 2.5), pt(5.0, 5.0)));
            p.drawRect(QRectF(pt(18.0, 2.5), pt(20.5, 5.0)));
            p.drawRect(QRectF(pt(2.5, 18.0), pt(5.0, 20.5)));
            p.drawRect(QRectF(pt(18.0, 18.0), pt(20.5, 20.5)));
            // Small arrow cursor inside
            QPolygonF arr;
            arr << pt(7, 7) << pt(7, 14) << pt(9.5, 12) << pt(12, 15) << pt(13, 14) << pt(10.5, 11) << pt(13, 10.5);
            p.drawPolygon(arr);
            break;
        }

        // 20. Fragment Tool (Mass Fragmentation)
        case CanvasTool::MassFragmentation: {
            // Bond line intersected by scissors / cleavage cut line with "MW" label
            p.setPen(QPen(Qt::black, val(1.4)));
            p.drawLine(pt(3, 17), pt(19, 7));
            // Cleavage slash line
            QPen slashPen(QColor(0xd9, 0x53, 0x4f), val(1.5), Qt::DashLine);
            p.setPen(slashPen);
            p.drawLine(pt(6, 6), pt(16, 20));
            // Scissors / cross mark at cut
            p.setPen(QPen(QColor(0xd9, 0x53, 0x4f), val(1.8)));
            p.drawLine(pt(9.5, 11), pt(12.5, 14));
            p.drawLine(pt(12.5, 11), pt(9.5, 14));
            // "MW" text
            QFont font("Helvetica", val(6.5), QFont::Bold);
            p.setFont(font);
            p.setPen(Qt::black);
            p.drawText(QRectF(pt(2, 2), pt(20, 9)), Qt::AlignHCenter, "MW");
            break;
        }

        // 21. Eraser
        case CanvasTool::Eraser: {
            // Angled drafting rubber block eraser
            QPolygonF pinkTip;
            pinkTip << pt(4, 15) << pt(10, 8) << pt(14, 11.5) << pt(8, 18.5);
            p.setPen(QPen(Qt::black, val(1.2)));
            p.setBrush(QColor(0xf5, 0x9a, 0x9a)); // Pink eraser tip
            p.drawPolygon(pinkTip);

            QPolygonF whiteBody;
            whiteBody << pt(10, 8) << pt(16, 4) << pt(20, 7.5) << pt(14, 11.5);
            p.setBrush(QColor(0xf0, 0xf0, 0xf0)); // Eraser body
            p.drawPolygon(whiteBody);
            break;
        }

        // 22. Pen
        case CanvasTool::Pen: {
            // Fountain pen nib pointing down-left
            QPolygonF nib;
            nib << pt(4, 20) << pt(10, 11) << pt(15, 6) << pt(18, 9) << pt(13, 14);
            p.setPen(QPen(Qt::black, val(1.2), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(QColor(0xe8, 0xe8, 0xe8));
            p.drawPolygon(nib);
            // Center slit & breather hole
            p.drawLine(pt(4, 20), pt(11, 13));
            p.setBrush(Qt::black);
            p.drawEllipse(pt(11, 13), val(1.2), val(1.2));
            break;
        }

        // 23. Text Tool
        case CanvasTool::TextAnnotation: {
            QFont font("Times New Roman", val(15), QFont::Bold);
            p.setFont(font);
            p.setPen(Qt::black);
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "A");
            break;
        }

        // 24. Arrow Tool
        case CanvasTool::ReactionArrowForward: {
            p.setPen(QPen(Qt::black, val(1.8), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3, 12), pt(18, 12));
            QPolygonF head;
            head << pt(19, 12) << pt(13, 8) << pt(13, 16);
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawPolygon(head);
            break;
        }

        // 25. Orbital Tool
        case CanvasTool::OrbitalTool: {
            // Figure-8 p-orbital: top lobe filled, bottom lobe outline
            QPainterPath topLobe;
            topLobe.moveTo(pt(11.5, 12));
            topLobe.cubicTo(pt(7, 8), pt(7, 4), pt(11.5, 3));
            topLobe.cubicTo(pt(16, 4), pt(16, 8), pt(11.5, 12));
            p.setPen(QPen(Qt::black, val(1.2)));
            p.setBrush(Qt::black);
            p.drawPath(topLobe);

            QPainterPath botLobe;
            botLobe.moveTo(pt(11.5, 12));
            botLobe.cubicTo(pt(7, 16), pt(7, 20), pt(11.5, 21));
            botLobe.cubicTo(pt(16, 20), pt(16, 16), pt(11.5, 12));
            p.setBrush(Qt::white);
            p.drawPath(botLobe);
            break;
        }

        // 26. Drawing Tool (Shapes)
        case CanvasTool::DrawingTool: {
            // Overlapping rectangle and oval shapes
            p.setPen(QPen(Qt::black, val(1.4)));
            p.drawRect(QRectF(pt(3, 4), pt(13, 13)));
            p.drawEllipse(QRectF(pt(8, 9), pt(19, 19)));
            break;
        }

        // 27. Bracket Tool
        case CanvasTool::BracketPolymer: {
            p.setPen(QPen(Qt::black, val(1.5)));
            // Left bracket [
            p.drawLine(pt(6, 4), pt(3, 4));
            p.drawLine(pt(3, 4), pt(3, 19));
            p.drawLine(pt(3, 19), pt(6, 19));
            // Right bracket ]
            p.drawLine(pt(15, 4), pt(18, 4));
            p.drawLine(pt(18, 4), pt(18, 19));
            p.drawLine(pt(18, 19), pt(15, 19));
            break;
        }

        // 28. Chemical Symbol
        case CanvasTool::ChemicalSymbols:
        case CanvasTool::ChargePositive: {
            // Encircled plus sign
            p.setPen(QPen(Qt::black, val(1.4)));
            p.drawEllipse(pt(11.5, 11.5), val(7.5), val(7.5));
            p.drawLine(pt(7, 11.5), pt(16, 11.5));
            p.drawLine(pt(11.5, 7), pt(11.5, 16));
            break;
        }

        // 29. Query Tools
        case CanvasTool::QueryTools: {
            // Encircled question mark ?
            p.setPen(QPen(Qt::black, val(1.4)));
            p.drawEllipse(pt(11.5, 11.5), val(7.5), val(7.5));
            QFont font("Helvetica", val(11), QFont::Bold);
            p.setFont(font);
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "?");
            break;
        }

        // 30. Advanced Tool (TLC Plate)
        case CanvasTool::TLCPlate: {
            // TLC plate outline
            p.setPen(QPen(Qt::black, val(1.3)));
            p.setBrush(QColor(0x27, 0xae, 0x60, 50));
            p.drawRoundedRect(QRectF(pt(5, 3), pt(18, 20)), val(1.5), val(1.5));
            // Solvent front dashed line
            p.setPen(QPen(Qt::darkGray, val(1.0), Qt::DashLine));
            p.drawLine(pt(6, 6), pt(17, 6));
            // Origin dashed line
            p.drawLine(pt(6, 17), pt(17, 17));
            // TLC spots
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawEllipse(pt(9, 12), val(1.5), val(1.5));
            p.drawEllipse(pt(14, 9), val(1.5), val(1.5));
            break;
        }

        // 31. Templates Tool
        case CanvasTool::TemplatesTool: {
            // 2x2 grid template box with shapes
            p.setPen(QPen(Qt::black, val(1.3)));
            p.drawRect(QRectF(pt(4, 4), pt(19, 19)));
            p.drawLine(pt(11.5, 4), pt(11.5, 19));
            p.drawLine(pt(4, 11.5), pt(19, 11.5));
            // Small shapes inside cells
            p.drawEllipse(pt(7.5, 7.5), val(2.2), val(2.2));
            QPolygonF smTri;
            smTri << pt(15, 6) << pt(13, 9.5) << pt(17, 9.5);
            p.drawPolygon(smTri);
            break;
        }

        // 32. Cyclobutane (4)
        case CanvasTool::Ring4: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawRect(QRectF(pt(4.5, 4.5), pt(18.5, 18.5)));
            break;
        }

        // 33. Cyclohexane (6)
        case CanvasTool::Ring6: {
            QPolygonF hexa;
            for (int i = 0; i < 6; ++i) {
                double a = -M_PI / 2.0 + i * (M_PI / 3.0);
                hexa << pt(11.5 + 8.2 * std::cos(a), 11.5 + 8.2 * std::sin(a));
            }
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(hexa);
            break;
        }

        // 34. Cyclooctane (8)
        case CanvasTool::Ring8: {
            QPolygonF octa;
            for (int i = 0; i < 8; ++i) {
                double a = -M_PI / 2.0 + i * (M_PI / 4.0);
                octa << pt(11.5 + 8.5 * std::cos(a), 11.5 + 8.5 * std::sin(a));
            }
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(octa);
            break;
        }

        // 35. Chair Cyclohexane 2
        case CanvasTool::RingChair2: {
            // Mirrored / flipped chair conformer 2 (top-right to bottom-left)
            QPolygonF chair;
            chair << pt(19, 11) << pt(14, 7) << pt(7, 8) << pt(3, 13) << pt(8, 17) << pt(15, 16);
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(chair);
            break;
        }

        // 36. Benzene Ring
        case CanvasTool::RingBenzene: {
            QPolygonF hexa;
            for (int i = 0; i < 6; ++i) {
                double a = -M_PI / 2.0 + i * (M_PI / 3.0);
                hexa << pt(11.5 + 8.2 * std::cos(a), 11.5 + 8.2 * std::sin(a));
            }
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPolygon(hexa);
            // Inscribed aromatic ring circle
            p.setPen(QPen(Qt::black, val(1.2)));
            p.drawEllipse(pt(11.5, 11.5), val(4.5), val(4.5));
            break;
        }

        // =========================================================================
        // EXPANDABLE PALETTE TOOL VARIANTS (CHEMDRAW COMPLETE PARITY)
        // =========================================================================

        // Bond Variants
        case CanvasTool::BondDoubleCentered: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3.5, 17.5), pt(17.5, 3.5));
            p.drawLine(pt(6.5, 20.5), pt(20.5, 6.5));
            break;
        }

        case CanvasTool::BondDoubleRing: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(19, 4));
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(7, 16), pt(16, 7));
            break;
        }

        case CanvasTool::BondQuadruple: {
            p.setPen(QPen(Qt::black, val(1.1), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(2, 14), pt(14, 2));
            p.drawLine(pt(4, 16.5), pt(16.5, 4));
            p.drawLine(pt(6.5, 19), pt(19, 6.5));
            p.drawLine(pt(9, 21.5), pt(21.5, 9));
            break;
        }

        case CanvasTool::BondDative: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(17, 6));
            QPolygonF tip;
            tip << pt(19, 4) << pt(13, 7.5) << pt(16.5, 11);
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawPolygon(tip);
            break;
        }

        case CanvasTool::BondDoubleEither: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3, 16), pt(16, 3));
            QPainterPath wave;
            wave.moveTo(pt(7, 20));
            wave.quadTo(pt(10, 19), pt(13, 16));
            wave.quadTo(pt(16, 13), pt(20, 7));
            p.drawPath(wave);
            break;
        }

        case CanvasTool::BondAny: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(19, 4));
            QFont font("Helvetica", val(8), QFont::Bold);
            p.setFont(font);
            p.setPen(QColor(0x00, 0x78, 0xd4));
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "?");
            break;
        }

        case CanvasTool::BondSingleOrDouble: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3, 16), pt(16, 3));
            QPen dPen(Qt::black, val(1.4), Qt::DashLine);
            QList<qreal> pat; pat << 2 << 2; dPen.setDashPattern(pat);
            p.setPen(dPen);
            p.drawLine(pt(7, 20), pt(20, 7));
            break;
        }

        case CanvasTool::BondSingleOrAromatic: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(19, 4));
            QFont font("Helvetica", val(7), QFont::Bold);
            p.setFont(font);
            p.setPen(QColor(0x9b, 0x59, 0xb6));
            p.drawText(QRectF(pt(10, 10), pt(22, 22)), Qt::AlignCenter, "Ar");
            break;
        }

        case CanvasTool::BondDoubleOrAromatic: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3, 16), pt(16, 3));
            p.drawLine(pt(7, 20), pt(20, 7));
            QFont font("Helvetica", val(7), QFont::Bold);
            p.setFont(font);
            p.setPen(QColor(0x9b, 0x59, 0xb6));
            p.drawText(QRectF(pt(10, 10), pt(22, 22)), Qt::AlignCenter, "Ar");
            break;
        }

        // Arrow Variants
        case CanvasTool::ReactionArrowEquilibrium: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            // Top arrow right with upper half barb
            p.drawLine(pt(3, 9), pt(19, 9));
            p.drawLine(pt(19, 9), pt(14, 5.5));
            // Bottom arrow left with lower half barb
            p.drawLine(pt(5, 15), pt(21, 15));
            p.drawLine(pt(5, 15), pt(10, 18.5));
            break;
        }

        case CanvasTool::ReactionArrowResonance: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(5, 12), pt(19, 12));
            // Left arrowhead
            QPolygonF hl; hl << pt(3, 12) << pt(8, 8.5) << pt(8, 15.5);
            p.setBrush(Qt::black); p.drawPolygon(hl);
            // Right arrowhead
            QPolygonF hr; hr << pt(21, 12) << pt(16, 8.5) << pt(16, 15.5);
            p.drawPolygon(hr);
            break;
        }

        case CanvasTool::ReactionArrowRetrosynthetic: {
            // Hollow retrosynthetic arrow (==>)
            QPolygonF retro;
            retro << pt(3, 9) << pt(14, 9) << pt(14, 5) << pt(21, 12) << pt(14, 19) << pt(14, 15) << pt(3, 15);
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::white);
            p.drawPolygon(retro);
            break;
        }

        case CanvasTool::ReactionArrowReversible: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            // Two full parallel arrows
            p.drawLine(pt(3, 9), pt(17, 9));
            QPolygonF hr; hr << pt(20, 9) << pt(15, 6.5) << pt(15, 11.5);
            p.setBrush(Qt::black); p.drawPolygon(hr);
            p.drawLine(pt(7, 15), pt(21, 15));
            QPolygonF hl; hl << pt(4, 15) << pt(9, 12.5) << pt(9, 17.5);
            p.drawPolygon(hl);
            break;
        }

        case CanvasTool::ReactionArrowNoReaction: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(3, 12), pt(17, 12));
            QPolygonF hr; hr << pt(20, 12) << pt(14, 8) << pt(14, 16);
            p.setBrush(Qt::black); p.drawPolygon(hr);
            // Red cross-slash (no reaction)
            p.setPen(QPen(QColor(0xd9, 0x53, 0x4f), val(2.0), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(8, 6), pt(14, 18));
            p.drawLine(pt(14, 6), pt(8, 18));
            break;
        }

        case CanvasTool::CurvedArrow: {
            // 2-electron curved mechanism arrow
            QPainterPath arc;
            arc.moveTo(pt(4, 18));
            arc.cubicTo(pt(4, 6), pt(14, 6), pt(18, 13));
            p.setPen(QPen(QColor(0xd9, 0x53, 0x4f), val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawPath(arc);
            // Full barb arrowhead
            QPolygonF head;
            head << pt(19.5, 14.5) << pt(14, 13) << pt(16.5, 8.5);
            p.setBrush(QColor(0xd9, 0x53, 0x4f));
            p.drawPolygon(head);
            break;
        }

        case CanvasTool::CurvedArrowFishhook: {
            // 1-electron radical mechanism fishhook arrow
            QPainterPath arc;
            arc.moveTo(pt(4, 18));
            arc.cubicTo(pt(4, 6), pt(14, 6), pt(18, 13));
            p.setPen(QPen(QColor(0xd9, 0x53, 0x4f), val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawPath(arc);
            // Single barb (fishhook)
            p.drawLine(pt(18, 13), pt(14, 13));
            break;
        }

        case CanvasTool::ReactionArrowArc: {
            QPainterPath arc;
            arc.arcMoveTo(QRectF(pt(3, 3), pt(21, 21)), 180);
            arc.arcTo(QRectF(pt(3, 3), pt(21, 21)), 180, -180);
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawPath(arc);
            QPolygonF head;
            head << pt(21, 12) << pt(16, 8.5) << pt(18.5, 14);
            p.setBrush(Qt::black);
            p.drawPolygon(head);
            break;
        }

        // Shape & Drawing Variants
        case CanvasTool::ShapeLine: {
            p.setPen(QPen(Qt::black, val(1.8), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(4, 19), pt(20, 5));
            break;
        }

        case CanvasTool::ShapeRectangle: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(pt(3.5, 4.5), pt(20.5, 19.5)));
            break;
        }

        case CanvasTool::ShapeRoundedRectangle: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRectF(pt(3.5, 4.5), pt(20.5, 19.5)), val(4), val(4));
            break;
        }

        case CanvasTool::ShapeEllipse: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QRectF(pt(3.5, 4.5), pt(20.5, 19.5)));
            break;
        }

        case CanvasTool::ShapeArc: {
            p.setPen(QPen(Qt::black, val(1.6), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            QPainterPath arc;
            arc.arcMoveTo(QRectF(pt(4, 4), pt(20, 20)), 0);
            arc.arcTo(QRectF(pt(4, 4), pt(20, 20)), 0, 90);
            p.drawPath(arc);
            break;
        }

        // Bracket Variants
        case CanvasTool::BracketSquare: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(6, 4), pt(3, 4));
            p.drawLine(pt(3, 4), pt(3, 20));
            p.drawLine(pt(3, 20), pt(6, 20));
            p.drawLine(pt(15, 4), pt(18, 4));
            p.drawLine(pt(18, 4), pt(18, 20));
            p.drawLine(pt(18, 20), pt(15, 20));
            break;
        }

        case CanvasTool::BracketRound:
        case CanvasTool::BracketCharge: {
            p.setPen(QPen(Qt::black, val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            QPainterPath leftP;
            leftP.moveTo(pt(6, 4)); leftP.quadTo(pt(2.5, 12), pt(6, 20));
            p.drawPath(leftP);
            QPainterPath rightP;
            rightP.moveTo(pt(15, 4)); rightP.quadTo(pt(18.5, 12), pt(15, 20));
            p.drawPath(rightP);
            break;
        }

        case CanvasTool::BracketCurly: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            QFont font("Helvetica", val(17));
            p.setFont(font);
            p.drawText(QRectF(pt(1, 2), pt(11, 22)), Qt::AlignCenter, "{");
            p.drawText(QRectF(pt(12, 2), pt(22, 22)), Qt::AlignCenter, "}");
            break;
        }

        case CanvasTool::BracketTransitionState: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(5, 4), pt(3, 4));
            p.drawLine(pt(3, 4), pt(3, 20));
            p.drawLine(pt(3, 20), pt(5, 20));
            p.drawLine(pt(14, 4), pt(16, 4));
            p.drawLine(pt(16, 4), pt(16, 20));
            p.drawLine(pt(16, 20), pt(14, 20));
            // Double dagger ‡ superscript
            QFont font("Helvetica", val(9), QFont::Bold);
            p.setFont(font);
            p.setPen(QColor(0xd9, 0x53, 0x4f));
            p.drawText(QRectF(pt(15, 1), pt(23, 11)), Qt::AlignCenter, "‡");
            break;
        }

        // Selection Variants
        case CanvasTool::SelectPolygonalLasso: {
            QPen pPen(Qt::black, val(1.2), Qt::DashLine);
            QList<qreal> pat; pat << 2 << 2; pPen.setDashPattern(pat);
            p.setPen(pPen);
            QPolygonF poly;
            poly << pt(4, 16) << pt(7, 6) << pt(17, 4) << pt(20, 15) << pt(12, 20);
            p.drawPolygon(poly);
            // Vertex nodes
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0x00, 0x78, 0xd4));
            for (const auto &node : poly) {
                p.drawEllipse(node, val(1.5), val(1.5));
            }
            break;
        }

        // Chemical Symbol Variants
        case CanvasTool::ChargeNegative: {
            p.setPen(QPen(Qt::black, val(1.4)));
            p.drawEllipse(pt(11.5, 11.5), val(7.5), val(7.5));
            p.drawLine(pt(7, 11.5), pt(16, 11.5));
            break;
        }

        case CanvasTool::ChargeRadical: {
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawEllipse(pt(11.5, 11.5), val(4.0), val(4.0));
            break;
        }

        case CanvasTool::ChargeLonePair: {
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawEllipse(pt(11.5, 7.5), val(2.6), val(2.6));
            p.drawEllipse(pt(11.5, 15.5), val(2.6), val(2.6));
            break;
        }

        case CanvasTool::ChargeRadicalCation: {
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawEllipse(pt(6.5, 11.5), val(2.8), val(2.8));
            p.setPen(QPen(Qt::black, val(1.2)));
            p.drawEllipse(pt(16.0, 11.5), val(5.0), val(5.0));
            p.drawLine(pt(13.5, 11.5), pt(18.5, 11.5));
            p.drawLine(pt(16.0, 9.0), pt(16.0, 14.0));
            break;
        }

        case CanvasTool::ChargeRadicalAnion: {
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::black);
            p.drawEllipse(pt(6.5, 11.5), val(2.8), val(2.8));
            p.setPen(QPen(Qt::black, val(1.2)));
            p.drawEllipse(pt(16.0, 11.5), val(5.0), val(5.0));
            p.drawLine(pt(13.5, 11.5), pt(18.5, 11.5));
            break;
        }

        // Biological / Biopolymer Variants
        case CanvasTool::SequenceAminoAcid: {
            p.setPen(QPen(Qt::black, val(1.2)));
            p.setBrush(QColor(0xe8, 0xf4, 0xf8));
            p.drawRoundedRect(QRectF(pt(3, 5), pt(21, 19)), val(3), val(3));
            QFont font("Helvetica", val(8), QFont::Bold);
            p.setFont(font);
            p.setPen(QColor(0x29, 0x80, 0xb9));
            p.drawText(QRectF(pt(3, 5), pt(21, 19)), Qt::AlignCenter, "AA");
            break;
        }

        case CanvasTool::SequenceDNA: {
            p.setPen(QPen(QColor(0x27, 0xae, 0x60), val(1.4), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            // Double helix wave
            QPainterPath w1, w2;
            w1.moveTo(pt(4, 7)); w1.quadTo(pt(11.5, 17), pt(19, 7));
            w2.moveTo(pt(4, 17)); w2.quadTo(pt(11.5, 7), pt(19, 17));
            p.drawPath(w1); p.drawPath(w2);
            p.drawLine(pt(7, 11), pt(7, 13));
            p.drawLine(pt(16, 11), pt(16, 13));
            break;
        }

        case CanvasTool::SequenceRNA: {
            p.setPen(QPen(QColor(0xe6, 0x7e, 0x22), val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            QPainterPath w;
            w.moveTo(pt(4, 16)); w.quadTo(pt(9, 6), pt(14, 16)); w.quadTo(pt(17, 21), pt(20, 12));
            p.drawPath(w);
            QFont font("Helvetica", val(6.5), QFont::Bold);
            p.setFont(font);
            p.setPen(QColor(0xe6, 0x7e, 0x22));
            p.drawText(QRectF(pt(1, 1), pt(12, 10)), Qt::AlignCenter, "RNA");
            break;
        }

        case CanvasTool::SequenceHELM: {
            p.setPen(QPen(Qt::black, val(1.2)));
            p.setBrush(QColor(0xec, 0xf0, 0xf1));
            p.drawRoundedRect(QRectF(pt(2, 6), pt(10, 17)), val(2), val(2));
            p.drawRoundedRect(QRectF(pt(14, 6), pt(22, 17)), val(2), val(2));
            p.drawLine(pt(10, 11.5), pt(14, 11.5));
            QFont font("Helvetica", val(6), QFont::Bold);
            p.setFont(font);
            p.setPen(Qt::black);
            p.drawText(QRectF(pt(2, 6), pt(10, 17)), Qt::AlignCenter, "H");
            p.drawText(QRectF(pt(14, 6), pt(22, 17)), Qt::AlignCenter, "M");
            break;
        }

        case CanvasTool::PlasmidMap: {
            p.setPen(QPen(Qt::black, val(1.4)));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(pt(11.5, 11.5), val(7.5), val(7.5));
            // Colored feature arc
            p.setPen(QPen(QColor(0x34, 0x98, 0xdb), val(2.4)));
            QPainterPath fArc;
            fArc.arcMoveTo(QRectF(pt(4, 4), pt(19, 19)), 30);
            fArc.arcTo(QRectF(pt(4, 4), pt(19, 19)), 30, 90);
            p.drawPath(fArc);
            // Tick mark
            p.setPen(QPen(Qt::red, val(1.4)));
            p.drawLine(pt(11.5, 2), pt(11.5, 5));
            break;
        }

        case CanvasTool::BioTemplateFlask: {
            // Erlenmeyer Flask
            QPolygonF fl;
            fl << pt(9, 4) << pt(14, 4) << pt(14, 8) << pt(20, 19) << pt(3, 19) << pt(9, 8);
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(QColor(0x34, 0x98, 0xdb, 60));
            p.drawPolygon(fl);
            p.drawLine(pt(8, 4), pt(15, 4)); // rim
            break;
        }

        case CanvasTool::BioTemplateBeaker: {
            p.setPen(QPen(Qt::black, val(1.4), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(QColor(0x2e, 0xcc, 0x71, 60));
            QPolygonF bk;
            bk << pt(3, 5) << pt(5, 5) << pt(5, 19) << pt(18, 19) << pt(18, 5) << pt(19, 5);
            p.drawPolygon(bk);
            break;
        }

        case CanvasTool::BioTemplateCondenser: {
            p.setPen(QPen(Qt::black, val(1.3), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(pt(7, 3), pt(16, 20))); // Outer jacket
            p.drawLine(pt(11.5, 1), pt(11.5, 22));    // Inner tube
            p.drawLine(pt(16, 7), pt(19, 7));         // Water inlet
            p.drawLine(pt(16, 16), pt(19, 16));       // Water outlet
            break;
        }

        case CanvasTool::BioTemplateCell: {
            p.setPen(QPen(QColor(0x16, 0xa0, 0x85), val(1.5)));
            p.setBrush(QColor(0x1a, 0xbc, 0x9c, 40));
            p.drawEllipse(pt(11.5, 11.5), val(8.5), val(7.0));
            // Nucleus inside
            p.setBrush(QColor(0x9b, 0x59, 0xb6, 150));
            p.drawEllipse(pt(11.5, 11.5), val(3.5), val(3.0));
            break;
        }

        case CanvasTool::BioTemplateMembrane: {
            // Bilayer lipid heads & tails
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0xe6, 0x7e, 0x22));
            for (int i = 0; i < 4; ++i) {
                double x = 4.5 + i * 4.6;
                p.drawEllipse(pt(x, 5), val(1.8), val(1.8));
                p.drawEllipse(pt(x, 18), val(1.8), val(1.8));
            }
            p.setPen(QPen(Qt::black, val(1.0)));
            for (int i = 0; i < 4; ++i) {
                double x = 4.5 + i * 4.6;
                p.drawLine(pt(x - 0.7, 7), pt(x - 0.7, 11));
                p.drawLine(pt(x + 0.7, 7), pt(x + 0.7, 11));
                p.drawLine(pt(x - 0.7, 16), pt(x - 0.7, 12));
                p.drawLine(pt(x + 0.7, 16), pt(x + 0.7, 12));
            }
            break;
        }

        case CanvasTool::BioTemplateAntibody: {
            // Y-shaped antibody
            p.setPen(QPen(QColor(0x29, 0x80, 0xb9), val(2.2), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(pt(11.5, 20), pt(11.5, 12));
            p.drawLine(pt(11.5, 12), pt(5, 5));
            p.drawLine(pt(11.5, 12), pt(18, 5));
            break;
        }

        case CanvasTool::BioTemplateReceptor: {
            // 7-TM GPCR serpentine receptor
            QPainterPath serp;
            serp.moveTo(pt(3, 19));
            for (int i = 0; i < 3; ++i) {
                double x = 5.0 + i * 5.0;
                serp.lineTo(pt(x, 5));
                serp.quadTo(pt(x + 1.2, 3), pt(x + 2.5, 5));
                serp.lineTo(pt(x + 2.5, 19));
                if (i < 2) serp.quadTo(pt(x + 3.7, 21), pt(x + 5.0, 19));
            }
            p.setPen(QPen(QColor(0x8e, 0x44, 0xad), val(1.5), Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawPath(serp);
            break;
        }

        default:
            p.setPen(pen);
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "?");
            break;
    }

    // Draw ChemDraw classic small subtle flyout triangle in bottom-right corner
    if (hasFlyoutTriangle) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x33, 0x33, 0x33));
        QPolygonF tri;
        tri << pt(23.5, 19.5) << pt(19.5, 23.5) << pt(23.5, 23.5);
        p.drawPolygon(tri);
    }

    return pix;
}

QIcon ChemDrawIcons::getActionIcon(ActionIcon icon, const QColor &color, int size) {
    QPixmap pixmap = getActionPixmap(icon, size * 2, color);
    pixmap.setDevicePixelRatio(2.0);
    return QIcon(pixmap);
}

QPixmap ChemDrawIcons::getActionPixmap(ActionIcon icon, int size, const QColor &color) {
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setRenderHint(QPainter::TextAntialiasing);

    double s = size / 20.0;
    auto pt = [s](double x, double y) { return QPointF(x * s, y * s); };
    auto val = [s](double v) { return v * s; };

    QPen pen(color, val(1.4), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (icon) {
        // Document & General
        case ActionIcon::NewDoc: {
            p.drawRect(QRectF(pt(4, 2), pt(14, 17)));
            p.drawLine(pt(11, 2), pt(14, 5));
            p.drawLine(pt(9, 7), pt(9, 13));
            p.drawLine(pt(6, 10), pt(12, 10));
            break;
        }
        case ActionIcon::OpenDoc: {
            QPolygonF folder;
            folder << pt(2, 6) << pt(7, 6) << pt(9, 8) << pt(17, 8) << pt(17, 16) << pt(2, 16);
            p.drawPolygon(folder);
            p.drawLine(pt(10, 11), pt(10, 5));
            p.drawLine(pt(8, 7), pt(10, 5));
            p.drawLine(pt(12, 7), pt(10, 5));
            break;
        }
        case ActionIcon::SaveDoc: {
            p.drawRect(QRectF(pt(3, 3), pt(17, 17)));
            p.drawRect(QRectF(pt(6, 3), pt(14, 8)));
            p.drawRect(QRectF(pt(6, 11), pt(14, 17)));
            break;
        }
        case ActionIcon::ExportPdf: {
            p.drawRect(QRectF(pt(4, 2), pt(16, 17)));
            QFont f("Helvetica", std::max(6.0, val(5.0)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(4, 5), pt(16, 15)), Qt::AlignCenter, "PDF");
            break;
        }
        case ActionIcon::Undo: {
            QPainterPath arc;
            arc.arcMoveTo(QRectF(pt(3, 5), pt(17, 15)), 0);
            arc.arcTo(QRectF(pt(3, 5), pt(17, 15)), 0, 160);
            p.drawPath(arc);
            p.drawLine(pt(3, 10), pt(6, 6));
            p.drawLine(pt(3, 10), pt(7, 12));
            break;
        }
        case ActionIcon::Redo: {
            QPainterPath arc;
            arc.arcMoveTo(QRectF(pt(3, 5), pt(17, 15)), 180);
            arc.arcTo(QRectF(pt(3, 5), pt(17, 15)), 180, -160);
            p.drawPath(arc);
            p.drawLine(pt(17, 10), pt(14, 6));
            p.drawLine(pt(17, 10), pt(13, 12));
            break;
        }
        case ActionIcon::Cut: {
            p.drawEllipse(pt(6, 15), val(2.5), val(2.5));
            p.drawEllipse(pt(14, 15), val(2.5), val(2.5));
            p.drawLine(pt(7.5, 13), pt(15, 3));
            p.drawLine(pt(12.5, 13), pt(5, 3));
            break;
        }
        case ActionIcon::Copy: {
            p.drawRect(QRectF(pt(6, 6), pt(16, 17)));
            p.drawPolyline(QPolygonF() << pt(4, 13) << pt(4, 3) << pt(13, 3));
            break;
        }
        case ActionIcon::Paste: {
            p.drawRect(QRectF(pt(4, 5), pt(14, 17)));
            p.drawRect(QRectF(pt(7, 2), pt(11, 6)));
            p.drawRect(QRectF(pt(8, 10), pt(17, 18)));
            break;
        }

        // Alignments
        case ActionIcon::AlignLeft: {
            p.drawLine(pt(3, 2), pt(3, 18));
            p.fillRect(QRectF(pt(5, 4), pt(15, 8)), color);
            p.fillRect(QRectF(pt(5, 11), pt(12, 15)), color);
            break;
        }
        case ActionIcon::AlignCenterH: {
            p.setPen(QPen(color, val(1), Qt::DashLine));
            p.drawLine(pt(10, 2), pt(10, 18));
            p.fillRect(QRectF(pt(4, 4), pt(16, 8)), color);
            p.fillRect(QRectF(pt(6, 11), pt(14, 15)), color);
            break;
        }
        case ActionIcon::AlignRight: {
            p.drawLine(pt(17, 2), pt(17, 18));
            p.fillRect(QRectF(pt(5, 4), pt(15, 8)), color);
            p.fillRect(QRectF(pt(8, 11), pt(15, 15)), color);
            break;
        }
        case ActionIcon::AlignTop: {
            p.drawLine(pt(2, 3), pt(18, 3));
            p.fillRect(QRectF(pt(4, 5), pt(8, 15)), color);
            p.fillRect(QRectF(pt(11, 5), pt(15, 12)), color);
            break;
        }
        case ActionIcon::AlignMiddleV: {
            p.setPen(QPen(color, val(1), Qt::DashLine));
            p.drawLine(pt(2, 10), pt(18, 10));
            p.fillRect(QRectF(pt(4, 4), pt(8, 16)), color);
            p.fillRect(QRectF(pt(11, 6), pt(15, 14)), color);
            break;
        }
        case ActionIcon::AlignBottom: {
            p.drawLine(pt(2, 17), pt(18, 17));
            p.fillRect(QRectF(pt(4, 5), pt(8, 15)), color);
            p.fillRect(QRectF(pt(11, 8), pt(15, 15)), color);
            break;
        }
        case ActionIcon::DistributeH: {
            p.drawLine(pt(3, 3), pt(3, 17));
            p.drawLine(pt(17, 3), pt(17, 17));
            p.fillRect(QRectF(pt(6, 6), pt(9, 14)), color);
            p.fillRect(QRectF(pt(11, 6), pt(14, 14)), color);
            break;
        }
        case ActionIcon::DistributeV: {
            p.drawLine(pt(3, 3), pt(17, 3));
            p.drawLine(pt(3, 17), pt(17, 17));
            p.fillRect(QRectF(pt(6, 6), pt(14, 9)), color);
            p.fillRect(QRectF(pt(6, 11), pt(14, 14)), color);
            break;
        }
        case ActionIcon::FlipH: {
            p.setPen(QPen(color, val(1), Qt::DashLine));
            p.drawLine(pt(10, 2), pt(10, 18));
            p.setPen(pen);
            p.drawLine(pt(4, 7), pt(7, 10));
            p.drawLine(pt(4, 13), pt(7, 10));
            p.drawLine(pt(16, 7), pt(13, 10));
            p.drawLine(pt(16, 13), pt(13, 10));
            p.drawLine(pt(5, 10), pt(15, 10));
            break;
        }
        case ActionIcon::FlipV: {
            p.setPen(QPen(color, val(1), Qt::DashLine));
            p.drawLine(pt(2, 10), pt(18, 10));
            p.setPen(pen);
            p.drawLine(pt(7, 4), pt(10, 7));
            p.drawLine(pt(13, 4), pt(10, 7));
            p.drawLine(pt(7, 16), pt(10, 13));
            p.drawLine(pt(13, 16), pt(10, 13));
            p.drawLine(pt(10, 5), pt(10, 15));
            break;
        }
        case ActionIcon::Rotate90: {
            QPainterPath arc;
            arc.arcMoveTo(QRectF(pt(3, 3), pt(17, 17)), 30);
            arc.arcTo(QRectF(pt(3, 3), pt(17, 17)), 30, 270);
            p.drawPath(arc);
            p.drawLine(pt(17, 10), pt(17, 6));
            p.drawLine(pt(17, 10), pt(13, 10));
            break;
        }
        case ActionIcon::Group: {
            p.setPen(QPen(color, val(1), Qt::DashLine));
            p.drawRect(QRectF(pt(2, 2), pt(18, 18)));
            p.fillRect(QRectF(pt(4, 5), pt(9, 10)), color);
            p.fillRect(QRectF(pt(11, 10), pt(16, 15)), color);
            break;
        }
        case ActionIcon::Ungroup: {
            p.setPen(QPen(color, val(1), Qt::DashLine));
            p.drawPolyline(QPolygonF() << pt(2, 9) << pt(2, 2) << pt(9, 2));
            p.drawPolyline(QPolygonF() << pt(11, 18) << pt(18, 18) << pt(18, 11));
            p.fillRect(QRectF(pt(4, 5), pt(8, 9)), color);
            p.fillRect(QRectF(pt(12, 11), pt(16, 15)), color);
            break;
        }

        // Structure & Intelligence
        case ActionIcon::Clean2D: {
            // Hexagon with magic sparkles
            QPolygonF hex;
            for (int i = 0; i < 6; ++i) {
                double a = i * M_PI / 3.0;
                hex << pt(9.0 + 5.5 * std::cos(a), 10.5 + 5.5 * std::sin(a));
            }
            p.drawPolygon(hex);
            p.drawLine(pt(16, 4), pt(18, 4));
            p.drawLine(pt(17, 3), pt(17, 5));
            p.drawLine(pt(15, 7), pt(17, 7));
            p.drawLine(pt(16, 6), pt(16, 8));
            break;
        }
        case ActionIcon::CheckStructure: {
            QPolygonF hex;
            for (int i = 0; i < 6; ++i) {
                double a = i * M_PI / 3.0;
                hex << pt(8.0 + 5.0 * std::cos(a), 10.0 + 5.0 * std::sin(a));
            }
            p.drawPolygon(hex);
            p.setPen(QPen(QColor(0x16, 0xa3, 0x4a), val(1.8)));
            p.drawLine(pt(12, 12), pt(14, 15));
            p.drawLine(pt(14, 15), pt(18, 8));
            break;
        }
        case ActionIcon::Conformer3D: {
            // Isometric 3D box wireframe
            QPolygonF top;
            top << pt(10, 3) << pt(16, 6) << pt(10, 9) << pt(4, 6);
            p.drawPolygon(top);
            p.drawLine(pt(4, 6), pt(4, 13));
            p.drawLine(pt(16, 6), pt(16, 13));
            p.drawLine(pt(10, 9), pt(10, 16));
            p.drawLine(pt(4, 13), pt(10, 16));
            p.drawLine(pt(10, 16), pt(16, 13));
            break;
        }
        case ActionIcon::NmrProton: {
            p.drawLine(pt(3, 17), pt(17, 17));
            p.drawLine(pt(7, 17), pt(7, 6));
            p.drawLine(pt(13, 17), pt(13, 10));
            QFont f("Helvetica", std::max(6.0, val(5.0)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(1, 2), pt(19, 9)), Qt::AlignRight, "¹H");
            break;
        }
        case ActionIcon::NmrCarbon: {
            p.drawLine(pt(3, 17), pt(17, 17));
            p.drawLine(pt(6, 17), pt(6, 7));
            p.drawLine(pt(10, 17), pt(10, 11));
            p.drawLine(pt(14, 17), pt(14, 5));
            QFont f("Helvetica", std::max(5.5, val(4.5)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(1, 2), pt(19, 8)), Qt::AlignRight, "¹³C");
            break;
        }
        case ActionIcon::NameToStructure: {
            QFont f("Helvetica", std::max(6.0, val(5.0)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(1, 4), pt(8, 14)), Qt::AlignCenter, "N");
            p.drawLine(pt(8, 10), pt(11, 10));
            p.drawLine(pt(10, 8), pt(11, 10));
            p.drawLine(pt(10, 12), pt(11, 10));
            QPolygonF hex;
            for (int i = 0; i < 6; ++i) {
                double a = i * M_PI / 3.0;
                hex << pt(15.0 + 3.5 * std::cos(a), 10.0 + 3.5 * std::sin(a));
            }
            p.drawPolygon(hex);
            break;
        }

        // BioDraw & Glassware
        case ActionIcon::Flask: {
            QPolygonF flask;
            flask << pt(8, 3) << pt(12, 3) << pt(12, 7) << pt(17, 16) << pt(3, 16) << pt(8, 7);
            p.drawPolygon(flask);
            p.drawLine(pt(7, 3), pt(13, 3));
            break;
        }
        case ActionIcon::Beaker: {
            p.drawPolyline(QPolygonF() << pt(3, 4) << pt(5, 4) << pt(5, 16) << pt(15, 16) << pt(15, 4));
            p.drawLine(pt(5, 4), pt(3, 4)); // Spout
            p.drawLine(pt(7, 8), pt(9, 8));
            p.drawLine(pt(7, 12), pt(9, 12));
            break;
        }
        case ActionIcon::Condenser: {
            p.drawRect(QRectF(pt(7, 4), pt(13, 16)));
            p.drawLine(pt(10, 2), pt(10, 18));
            p.drawLine(pt(13, 6), pt(16, 6));
            p.drawLine(pt(4, 14), pt(7, 14));
            break;
        }
        case ActionIcon::Cell: {
            p.drawEllipse(pt(10, 10), val(7.5), val(6.5));
            p.drawEllipse(pt(9, 9), val(2.5), val(2.5));
            break;
        }
        case ActionIcon::Membrane: {
            for (int i = 0; i < 4; ++i) {
                double x = 4.0 + i * 4.0;
                p.drawEllipse(pt(x, 5), val(1.2), val(1.2));
                p.drawLine(pt(x, 6.2), pt(x, 9.5));
                p.drawEllipse(pt(x, 15), val(1.2), val(1.2));
                p.drawLine(pt(x, 13.8), pt(x, 10.5));
            }
            break;
        }
        case ActionIcon::DnaHelix: {
            QPainterPath s1, s2;
            s1.moveTo(pt(4, 4));
            s1.cubicTo(pt(10, 8), pt(10, 12), pt(16, 16));
            s2.moveTo(pt(16, 4));
            s2.cubicTo(pt(10, 8), pt(10, 12), pt(4, 16));
            p.drawPath(s1);
            p.drawPath(s2);
            p.drawLine(pt(7, 7), pt(13, 7));
            p.drawLine(pt(7, 13), pt(13, 13));
            break;
        }
        case ActionIcon::Plasmid: {
            p.drawEllipse(pt(10, 10), val(6.5), val(6.5));
            p.drawLine(pt(10, 3.5), pt(10, 1.5));
            p.drawLine(pt(16.5, 10), pt(18.5, 10));
            p.drawLine(pt(14, 14), pt(15.5, 15.5));
            break;
        }
        case ActionIcon::Antibody: {
            p.drawLine(pt(10, 10), pt(10, 17));
            p.drawLine(pt(10, 10), pt(5, 5));
            p.drawLine(pt(10, 10), pt(15, 5));
            p.drawLine(pt(3.5, 6.5), pt(6.5, 3.5));
            p.drawLine(pt(13.5, 3.5), pt(16.5, 6.5));
            break;
        }
        case ActionIcon::Receptor: {
            QPainterPath serp;
            serp.moveTo(pt(3, 15));
            for (int i = 0; i < 3; ++i) {
                double x = 4.5 + i * 4.0;
                serp.lineTo(pt(x, 5));
                serp.quadTo(pt(x + 1.0, 3.5), pt(x + 2.0, 5));
                serp.lineTo(pt(x + 2.0, 15));
                if (i < 2) serp.quadTo(pt(x + 3.0, 16.5), pt(x + 4.0, 15));
            }
            p.drawPath(serp);
            break;
        }

        // Biopolymers
        case ActionIcon::AminoAcid: {
            QFont f("Helvetica", std::max(6.0, val(5.0)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(1, 3), pt(19, 17)), Qt::AlignCenter, "AA");
            p.drawRect(QRectF(pt(2, 4), pt(18, 16)));
            break;
        }
        case ActionIcon::DnaOligo: {
            QFont f("Helvetica", std::max(5.5, val(4.5)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(1, 3), pt(19, 17)), Qt::AlignCenter, "DNA");
            p.drawRect(QRectF(pt(1, 4), pt(19, 16)));
            break;
        }
        case ActionIcon::RnaOligo: {
            QFont f("Helvetica", std::max(5.5, val(4.5)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(pt(1, 3), pt(19, 17)), Qt::AlignCenter, "RNA");
            p.drawRect(QRectF(pt(1, 4), pt(19, 16)));
            break;
        }

        // Text Formatting
        case ActionIcon::TextBold: {
            QFont f("Helvetica", std::max(8.0, val(8.0)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "B");
            break;
        }
        case ActionIcon::TextItalic: {
            QFont f("Helvetica", std::max(8.0, val(8.0)), QFont::Normal);
            f.setItalic(true);
            p.setFont(f);
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "I");
            break;
        }
        case ActionIcon::TextUnderline: {
            QFont f("Helvetica", std::max(8.0, val(8.0)), QFont::Normal);
            p.setFont(f);
            p.drawText(QRectF(0, -val(2), size, size), Qt::AlignCenter, "U");
            p.drawLine(pt(5, 16), pt(15, 16));
            break;
        }
        case ActionIcon::Subscript: {
            QFont f1("Helvetica", std::max(7.0, val(7.0)));
            p.setFont(f1);
            p.drawText(QRectF(pt(2, 3), pt(10, 15)), Qt::AlignCenter, "X");
            QFont f2("Helvetica", std::max(5.0, val(4.5)), QFont::Bold);
            p.setFont(f2);
            p.drawText(QRectF(pt(11, 8), pt(18, 17)), Qt::AlignCenter, "2");
            break;
        }
        case ActionIcon::Superscript: {
            QFont f1("Helvetica", std::max(7.0, val(7.0)));
            p.setFont(f1);
            p.drawText(QRectF(pt(2, 4), pt(10, 16)), Qt::AlignCenter, "X");
            QFont f2("Helvetica", std::max(5.0, val(4.5)), QFont::Bold);
            p.setFont(f2);
            p.drawText(QRectF(pt(11, 2), pt(18, 11)), Qt::AlignCenter, "2");
            break;
        }
        case ActionIcon::FormulaSubscript: {
            QFont f1("Helvetica", std::max(6.0, val(5.0)), QFont::Bold);
            p.setFont(f1);
            p.drawText(QRectF(pt(1, 4), pt(13, 16)), Qt::AlignCenter, "CH");
            QFont f2("Helvetica", std::max(4.5, val(4.0)), QFont::Bold);
            p.setFont(f2);
            p.drawText(QRectF(pt(13, 8), pt(19, 17)), Qt::AlignCenter, "2");
            break;
        }

        // View & Zoom
        case ActionIcon::ZoomIn: {
            p.drawEllipse(pt(8, 8), val(5.0), val(5.0));
            p.drawLine(pt(12, 12), pt(17, 17));
            p.drawLine(pt(8, 5.5), pt(8, 10.5));
            p.drawLine(pt(5.5, 8), pt(10.5, 8));
            break;
        }
        case ActionIcon::ZoomOut: {
            p.drawEllipse(pt(8, 8), val(5.0), val(5.0));
            p.drawLine(pt(12, 12), pt(17, 17));
            p.drawLine(pt(5.5, 8), pt(10.5, 8));
            break;
        }
        case ActionIcon::ZoomFit: {
            p.drawRect(QRectF(pt(4, 4), pt(16, 16)));
            p.drawLine(pt(2, 7), pt(4, 4));
            p.drawLine(pt(7, 2), pt(4, 4));
            p.drawLine(pt(18, 13), pt(16, 16));
            p.drawLine(pt(13, 18), pt(16, 16));
            break;
        }
        case ActionIcon::Zoom100: {
            QFont f("Helvetica", std::max(5.5, val(4.5)), QFont::Bold);
            p.setFont(f);
            p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, "1:1");
            break;
        }
    }

    return pix;
}

} // namespace MolForge
