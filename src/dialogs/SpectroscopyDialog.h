#pragma once

#include <QDialog>
#include <QTabWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QSplitter>
#include "model/Molecule.h"
#include "spectroscopy/SpectrumData.h"
#include "spectroscopy/databases/SpectralDatabaseConnector.h"

namespace MolForge {

class SpectrumPlotWidget : public QWidget {
    Q_OBJECT
public:
    explicit SpectrumPlotWidget(QWidget *parent = nullptr);
    void setSpectrum(const SpectrumData &data);
    const SpectrumData& spectrum() const { return m_data; }
    void resetZoom();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

signals:
    void cursorHover(double xVal, double yVal);

private:
    SpectrumData m_data;
    QPoint m_cursorPos;
    bool m_hasCursor{false};

    // Zooming
    bool m_isSelectingZoom{false};
    QPoint m_zoomStart;
    QPoint m_zoomEnd;
    bool m_hasCustomZoom{false};
    double m_zoomMinX{0.0};
    double m_zoomMaxX{0.0};
    double m_zoomMaxY{100.0};
};

class SpectroscopyDialog : public QDialog {
    Q_OBJECT
public:
    explicit SpectroscopyDialog(const Molecule &mol, QWidget *parent = nullptr);
    ~SpectroscopyDialog() override = default;

private slots:
    void onTabChanged(int index);
    void onImportExperimentalClicked();
    void onExportCsvClicked();
    void onExportPlotClicked();
    void onCopyPeaksClicked();
    void onSearchDatabaseClicked();
    void onDatabaseResultSelected();
    void onOverlayReferenceClicked();
    void onOpenWebRecordClicked();
    void onClearComparisonClicked();

private:
    Molecule m_mol;
    QTabWidget *m_tabWidget{nullptr};
    SpectrumPlotWidget *m_plotWidget{nullptr};
    QTableWidget *m_peakTable{nullptr};
    QLabel *m_statusBadge{nullptr};
    QLabel *m_cursorLabel{nullptr};

    // Database Search & Reference UI
    QComboBox *m_dbSelector{nullptr};
    QLineEdit *m_dbQueryInput{nullptr};
    QTableWidget *m_dbResultsTable{nullptr};
    QTextEdit *m_dbMetadataText{nullptr};
    QPushButton *m_overlayBtn{nullptr};
    QPushButton *m_openWebBtn{nullptr};
    QPushButton *m_clearCompBtn{nullptr};

    QList<SpectralRecord> m_currentSearchResults;

    SpectrumData m_massSpec;
    SpectrumData m_tandemMs;
    SpectrumData m_infrared;
    SpectrumData m_raman;
    SpectrumData m_nmr1H;
    SpectrumData m_nmr13C;
    SpectrumData m_twoDNmr;
    SpectrumData m_uvVis;
    SpectrumData m_esr;

    // Sub-controls for contextual modes
    QComboBox *m_twoDTypeCombo{nullptr};
    QComboBox *m_irModeCombo{nullptr};
    QLabel *m_techniqueDetailLabel{nullptr};

    void setupUi();
    void computeAllPredictions();
    void updateViewForCurrentTab();
    SpectrumData& currentSpectrumData();
    void executeDatabaseSearch(const QString &queryTerm = "");

private slots:
    void onTwoDTypeChanged(int index);
    void onIrModeChanged(int index);
};

} // namespace MolForge
