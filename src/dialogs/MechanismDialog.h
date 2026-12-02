#pragma once

#include <QDialog>
#include <QTabWidget>
#include <QListWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include "mechanism/MechanismEngine.h"

namespace MolForge {

class MechanismDialog : public QDialog {
    Q_OBJECT
public:
    explicit MechanismDialog(QWidget *parent = nullptr);
    ~MechanismDialog() override = default;

signals:
    void insertMechanismRequested(const MechanismStep &step);
    void insertSchemeRequested(const ReactionScheme &scheme);

private slots:
    void onMechanismSelected(int row);
    void onVerifyElectronFlow();
    void onInsertClicked();

    // Tab 2: Resonance
    void onResonanceSchemeSelected(int row);
    void onInsertResonanceClicked();

    // Tab 3: Scheme Alignment & Cleanup
    void onSchemeSelected(int row);
    void onAlignReactionClicked();
    void onInsertSchemeClicked();

private:
    QTabWidget *m_tabs{nullptr};

    // Tab 1: Mechanism
    QList<MechanismStep> m_predefinedSteps;
    int m_currentIdx{0};
    QListWidget *m_mechList{nullptr};
    QLabel *m_titleLabel{nullptr};
    QLabel *m_descLabel{nullptr};
    QTableWidget *m_arrowTable{nullptr};
    QLabel *m_validationStatusLabel{nullptr};
    QPushButton *m_verifyBtn{nullptr};
    QPushButton *m_insertBtn{nullptr};

    // Tab 2: Resonance Contributors (Images 5, 6, 7)
    QList<ReactionScheme> m_predefinedSchemes;
    int m_currentSchemeIdx{0};
    QListWidget *m_resList{nullptr};
    QLabel *m_resTitleLabel{nullptr};
    QLabel *m_resDescLabel{nullptr};
    QTableWidget *m_resTable{nullptr};
    QPushButton *m_insertResBtn{nullptr};

    // Tab 3: Scheme Alignment & Conditions
    QComboBox *m_schemeCombo{nullptr};
    QLabel *m_conditionsLabel{nullptr};
    QLabel *m_alignStatusLabel{nullptr};
    QPushButton *m_alignBtn{nullptr};
    QPushButton *m_insertSchemeBtn{nullptr};

    void setupUi();
    void updateStepView();
    void updateResonanceView();
    void updateSchemeView();
};

} // namespace MolForge
