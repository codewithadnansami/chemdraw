#pragma once

#include "model/Document.h"
#include <QString>

namespace MolForge {

class SvgExporter {
public:
    static bool exportToSvg(const Document &doc, const QString &filePath, double margin = 20.0);
};

} // namespace MolForge
