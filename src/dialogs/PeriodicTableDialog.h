#pragma once

#include <QDialog>
#include <QString>

class QGridLayout;
class QLabel;

namespace MolForge {

class PeriodicTableDialog : public QDialog {
    Q_OBJECT
public:
    explicit PeriodicTableDialog(QWidget *parent = nullptr);
    QString selectedElement() const { return m_selectedElement; }

signals:
    void elementSelected(const QString &element);

private:
    QString m_selectedElement{"C"};
    QLabel *m_detailsLabel{nullptr};

    void setupUi();
    void selectElement(const QString &elem);
};

} // namespace MolForge
