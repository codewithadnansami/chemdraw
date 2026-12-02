#pragma once

#include <QString>
#include <QColor>
#include <QList>
#include <QHash>

namespace MolForge {

struct ElementInfo {
    int atomicNumber{0};
    QString symbol;
    QString name;
    double atomicMass{0.0};
    double exactMass{0.0};
    double covalentRadius{0.75}; // in Angstroms
    QColor cpkColor{0x80, 0x80, 0x80};
    int defaultValence{4};
    int group{0};
    int period{0};
};

class PeriodicTable {
public:
    static const PeriodicTable& instance();

    const ElementInfo* get(int atomicNumber) const;
    const ElementInfo* get(const QString &symbol) const;
    QList<ElementInfo> allElements() const;
    bool isValidElement(const QString &symbol) const;
    QColor elementColor(const QString &symbol) const;

private:
    PeriodicTable();
    void init();

    QHash<int, ElementInfo> m_byNumber;
    QHash<QString, int> m_bySymbol;
    QList<ElementInfo> m_list;
};

} // namespace MolForge
