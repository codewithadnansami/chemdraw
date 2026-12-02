#pragma once

#include "Atom.h"
#include <QString>
#include <QHash>
#include <QSet>
#include <QList>
#include <QPointF>
#include <QStringList>

namespace MolForge {

class Molecule;

struct AbbreviationInfo {
    QString name;             // e.g. "OMe"
    QString fullName;         // e.g. "Methoxy"
    QString attachmentElement;// e.g. "O"
    QString reversedName;     // e.g. "MeO" (when bonded from the right)
    bool canExpand{false};
};

class ChemicalAbbreviationManager {
public:
    struct CustomAbbreviation {
        QString name;
        QString smiles;
        int attachmentAtomIndex{0};
    };

    static const ChemicalAbbreviationManager& instance();

    bool isKnownAbbreviation(const QString &text) const;
    bool isRGroup(const QString &text) const;
    AtomLabelType classifyLabel(const QString &text) const;

    QString reversedLabel(const QString &text) const;
    QString formattedTypography(const QString &text) const;

    bool canExpand(const QString &text) const;
    bool expandAbbreviation(Molecule &mol, uint64_t atomId, double bondLength = 28.0) const;
    bool registerCustomAbbreviation(const QString &name, const QString &smiles,
                                    int attachmentAtomPosition, QString *error = nullptr) const;
    bool removeCustomAbbreviation(const QString &name) const;
    QStringList customAbbreviations() const;
    bool customAbbreviation(const QString &name, CustomAbbreviation *result) const;

private:
    ChemicalAbbreviationManager();
    void init();
    void loadCustomAbbreviations() const;

    mutable QHash<QString, AbbreviationInfo> m_abbreviations;
    mutable QHash<QString, CustomAbbreviation> m_customAbbreviations;
    QSet<QString> m_rGroups;
};

} // namespace MolForge
