#pragma once

#include "model/Document.h"
#include <QString>
#include <QImage>

namespace MolForge {

class ImageExporter {
public:
    static QImage renderToImage(const Document &doc, double scaleFactor = 2.0, bool transparentBg = false);
    static bool exportToImageFile(const Document &doc, const QString &filePath, double scaleFactor = 2.0, bool transparentBg = false);
    static bool exportToPdf(const Document &doc, const QString &filePath);
};

} // namespace MolForge
