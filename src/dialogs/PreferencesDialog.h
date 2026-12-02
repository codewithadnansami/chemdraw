#pragma once

#include <QDialog>
#include "model/Document.h"

class QComboBox;
class QDoubleSpinBox;
class QCheckBox;

namespace MolForge {

class PreferencesDialog : public QDialog {
    Q_OBJECT
public:
    explicit PreferencesDialog(DocumentStyle *style, PageSetup *pageSetup, QWidget *parent = nullptr);

signals:
    void themeChanged(bool darkTheme);
    void preferencesApplied();

private:
    DocumentStyle *m_style;
    PageSetup *m_pageSetup;

    QComboBox *m_themeCombo{nullptr};
    QComboBox *m_colorModeCombo{nullptr};
    QDoubleSpinBox *m_bondLenSpin{nullptr};
    QDoubleSpinBox *m_lineWidthSpin{nullptr};
    QDoubleSpinBox *m_angleSnapSpin{nullptr};
    QCheckBox *m_gridCheck{nullptr};
    QDoubleSpinBox *m_gridSizeSpin{nullptr};

    void setupUi();
    void applySettings();
};

} // namespace MolForge
