#pragma once

#include <QDialog>
#include <QListWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QSplitter>
#include "structures/StructureLibrary.h"
#include "canvas/ChemCanvas.h"

namespace MolForge {

class TemplatePreviewWidget : public QWidget {
    Q_OBJECT
public:
    explicit TemplatePreviewWidget(QWidget *parent = nullptr);
    void setItem(const ChemicalTemplateItem &item);
    const ChemicalTemplateItem& item() const { return m_item; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    ChemicalTemplateItem m_item;
};

class StructureLibraryDialog : public QDialog {
    Q_OBJECT
public:
    explicit StructureLibraryDialog(ChemCanvas *canvas, QWidget *parent = nullptr);

    ChemicalTemplateItem selectedTemplate() const;

private slots:
    void onCategoryChanged(int row);
    void onTemplateSelected(int row);
    void onInsertClicked();
    void onCopySmilesClicked();

private:
    void setupUi();
    void populateTemplates(StructureCategory cat, bool all = false);

    ChemCanvas *m_canvas{nullptr};
    QListWidget *m_categoryList{nullptr};
    QListWidget *m_templateList{nullptr};
    TemplatePreviewWidget *m_previewWidget{nullptr};
    QLabel *m_nameLabel{nullptr};
    QLabel *m_categoryLabel{nullptr};
    QLabel *m_formulaLabel{nullptr};
    QLabel *m_smilesLabel{nullptr};
    QLabel *m_descLabel{nullptr};

    QList<ChemicalTemplateItem> m_currentItems;
};

} // namespace MolForge
