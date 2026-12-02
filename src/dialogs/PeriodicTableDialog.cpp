#include "PeriodicTableDialog.h"
#include "chemistry/PeriodicTable.h"
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>

namespace MolForge {

PeriodicTableDialog::PeriodicTableDialog(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Periodic Table of the Elements — MolForge");
    resize(850, 480);
    setupUi();
}

void PeriodicTableDialog::setupUi() {
    auto *mainLayout = new QVBoxLayout(this);

    auto *grid = new QGridLayout();
    grid->setSpacing(3);

    const auto &pt = PeriodicTable::instance();
    for (const auto &elem : pt.allElements()) {
        if (elem.period <= 0 || elem.group <= 0) continue;
        auto *btn = new QPushButton(elem.symbol);
        btn->setFixedSize(38, 38);
        btn->setToolTip(QString("%1 (%2)\nAtomic Number: %3\nWeight: %4")
                            .arg(elem.name).arg(elem.symbol).arg(elem.atomicNumber).arg(elem.atomicMass));

        // Color coding button based on group/type
        QString bg = elem.cpkColor.name();
        btn->setStyleSheet(QString("QPushButton { background-color: %1; color: %2; font-weight: bold; border-radius: 4px; border: 1px solid #555; }"
                                   "QPushButton:hover { border: 2px solid #0078d4; }")
                               .arg(bg)
                               .arg(elem.cpkColor.lightness() > 140 ? "#000" : "#FFF"));

        connect(btn, &QPushButton::clicked, this, [this, elem] {
            selectElement(elem.symbol);
        });

        grid->addWidget(btn, elem.period - 1, elem.group - 1);
    }

    mainLayout->addLayout(grid);

    m_detailsLabel = new QLabel("Select an element to view details");
    m_detailsLabel->setStyleSheet("font-size: 13px; font-weight: bold; padding: 6px; background: #2b2b2b; color: #eee; border-radius: 4px;");
    mainLayout->addWidget(m_detailsLabel);

    auto *btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btnBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btnBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(btnBox);
}

void PeriodicTableDialog::selectElement(const QString &elem) {
    m_selectedElement = elem;
    const auto *info = PeriodicTable::instance().get(elem);
    if (info) {
        m_detailsLabel->setText(QString("Element: %1 (%2)  |  Atomic #: %3  |  Mass: %4 g/mol  |  Exact Mass: %5  |  Radius: %6 Å  |  Valence: %7")
                                    .arg(info->name)
                                    .arg(info->symbol)
                                    .arg(info->atomicNumber)
                                    .arg(info->atomicMass, 0, 'f', 4)
                                    .arg(info->exactMass, 0, 'f', 6)
                                    .arg(info->covalentRadius, 0, 'f', 2)
                                    .arg(info->defaultValence));
    }
    emit elementSelected(elem);
}

} // namespace MolForge
