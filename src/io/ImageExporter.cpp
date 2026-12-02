#include "ImageExporter.h"
#include <QPainter>
#include <QPdfWriter>
#include <QPageSize>
#include <algorithm>

namespace MolForge {

QImage ImageExporter::renderToImage(const Document &doc, double scaleFactor, bool transparentBg) {
    QRectF bounds = doc.boundingRect();
    if (bounds.isEmpty()) {
        bounds = QRectF(0, 0, 400, 300);
    }
    bounds.adjust(-20, -20, 20, 20);

    int w = static_cast<int>(bounds.width() * scaleFactor);
    int h = static_cast<int>(bounds.height() * scaleFactor);

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(transparentBg ? Qt::transparent : Qt::white);

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.scale(scaleFactor, scaleFactor);
    painter.translate(-bounds.topLeft());

    // Render molecules
    const auto &style = doc.style();
    double lw = style.lineWidth;
    QPen bondPen(Qt::black, lw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    for (const auto &mol : doc.molecules()) {
        if (!mol.isVisible()) continue;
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

            painter.setPen(bondPen);
            if (b.order() == BondOrder::Single) {
                if (b.style() == BondStyle::Wedge) {
                    QPolygonF wedge;
                    double bw = style.boldBondWidth * 1.8;
                    wedge << p1 << (p2 + perp * bw) << (p2 - perp * bw);
                    painter.setBrush(Qt::black);
                    painter.drawPolygon(wedge);
                } else if (b.style() == BondStyle::HashedWedge) {
                    int numHashes = std::max(4, static_cast<int>(len / style.hashSpacing));
                    for (int i = 1; i <= numHashes; ++i) {
                        double t = static_cast<double>(i) / numHashes;
                        QPointF mid = p1 + v * t;
                        double hw = (style.boldBondWidth * 1.8) * t;
                        painter.drawLine(mid - perp * hw, mid + perp * hw);
                    }
                } else {
                    painter.drawLine(p1, p2);
                }
            } else if (b.order() == BondOrder::Double) {
                double offset = style.bondSpacing * 0.5;
                painter.drawLine(p1 + perp * offset, p2 + perp * offset);
                painter.drawLine(p1 - perp * offset, p2 - perp * offset);
            } else if (b.order() == BondOrder::Triple) {
                double offset = style.bondSpacing * 0.7;
                painter.drawLine(p1, p2);
                painter.drawLine(p1 + perp * offset, p2 + perp * offset);
                painter.drawLine(p1 - perp * offset, p2 - perp * offset);
            }
        }

        QFont font(style.fontFamily, style.fontSize, QFont::Bold);
        painter.setFont(font);
        QFontMetrics fm(font);

        for (const auto &at : mol.atoms()) {
            QPointF p = at.position();
            bool isSkeletalCarbon = (at.element() == "C" && mol.connectedBonds(at.id()).size() > 0 &&
                                     at.formalCharge() == 0 && at.radical() == RadicalType::None);

            if (!isSkeletalCarbon) {
                QString label = at.element();
                int hCount = mol.implicitHydrogens(at.id());
                if (hCount > 0 && at.element() != "C") {
                    label += "H";
                    if (hCount > 1) label += QString::number(hCount);
                }

                QRect textRect = fm.boundingRect(label);
                QRectF bgRect(p.x() - textRect.width() / 2.0 - 2, p.y() - textRect.height() / 2.0 - 1,
                              textRect.width() + 4, textRect.height() + 2);

                painter.setPen(Qt::NoPen);
                painter.setBrush(Qt::white);
                painter.drawRect(bgRect);

                painter.setPen(Qt::black);
                painter.drawText(bgRect, Qt::AlignCenter, label);
            }
        }
    }

    return img;
}

bool ImageExporter::exportToImageFile(const Document &doc, const QString &filePath, double scaleFactor, bool transparentBg) {
    QImage img = renderToImage(doc, scaleFactor, transparentBg);
    return img.save(filePath);
}

bool ImageExporter::exportToPdf(const Document &doc, const QString &filePath) {
    QPdfWriter writer(filePath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setResolution(300);

    QPainter painter(&writer);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    // Simple document render to PDF page
    QImage img = renderToImage(doc, 4.0, false);
    painter.drawImage(QRect(500, 500, img.width() / 2, img.height() / 2), img);
    painter.end();
    return true;
}

} // namespace MolForge
