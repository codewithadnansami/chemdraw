#pragma once

#include <QDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include "model/Bond.h"

namespace MolForge {

class BondPropertiesDialog : public QDialog {
    Q_OBJECT
public:
    explicit BondPropertiesDialog(const Bond &bond, QWidget *parent = nullptr);

    BondOrder selectedOrder() const;
    BondStyle selectedStyle() const;
    QString selectedTopology() const;
    QString selectedReactingCenter() const;
    double selectedThickness() const;
    QColor selectedColor() const;
    QColor selectedHighlightColor() const;

private slots:
    void onSelectColor();
    void onSelectHighlightColor(const QColor &color);

private:
    QComboBox *m_typeCombo{nullptr};
    QComboBox *m_topologyCombo{nullptr};
    QComboBox *m_reactingCenterCombo{nullptr};
    QDoubleSpinBox *m_thicknessSpin{nullptr};
    QPushButton *m_colorBtn{nullptr};
    QLabel *m_highlightLabel{nullptr};

    QColor m_color{Qt::black};
    QColor m_highlightColor{Qt::transparent};

    void setupUi(const Bond &bond);
};

} // namespace MolForge
