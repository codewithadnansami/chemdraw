#pragma once

#include <QDialog>
#include <QLabel>
#include <QRadioButton>
#include <QCheckBox>
#include <QPushButton>
#include "model/Molecule.h"

namespace MolForge {

class StructurePreviewWidget : public QWidget {
    Q_OBJECT
public:
    explicit StructurePreviewWidget(QWidget *parent = nullptr);
    void setMolecule(const Molecule &mol);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Molecule m_mol;
};

class IupacNameDialog : public QDialog {
    Q_OBJECT
public:
    explicit IupacNameDialog(const Molecule &mol, QWidget *parent = nullptr);

    QString selectedName() const;
    bool pasteCaptionOnCanvas() const;

signals:
    void placeCaptionRequested(const QString &caption);

private slots:
    void updateDisplayedName();
    void onCopyClicked();
    void onPlaceOnCanvasClicked();

private:
    Molecule m_molecule;
    QString m_preferredIupacName;
    QString m_traditionalName;
    QString m_resolutionStatus;

    QLabel *m_headerLabel{nullptr};
    QRadioButton *m_preferredRadio{nullptr};
    QRadioButton *m_traditionalRadio{nullptr};
    QCheckBox *m_singleFragmentCheck{nullptr};
    QCheckBox *m_pasteOnCanvasCheck{nullptr};
    StructurePreviewWidget *m_previewWidget{nullptr};
    QLabel *m_propsSummaryLabel{nullptr};
    QPushButton *m_copyBtn{nullptr};
    QPushButton *m_placeBtn{nullptr};
};

} // namespace MolForge
