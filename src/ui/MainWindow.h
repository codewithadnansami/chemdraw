#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <QToolBar>
#include <QDockWidget>
#include <QLabel>
#include <QComboBox>
#include <QFontComboBox>
#include <QListWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QButtonGroup>
#include <QToolButton>
#include <QSlider>
#include <QTableWidget>
#include <QPushButton>
#include <QMap>
#include "canvas/ChemCanvas.h"

namespace MolForge {

class ChemDrawExpandablePalette;
class ChemDrawToolButton;

enum class StudioMode {
    Drawing,
    Spectroscopy,
    Database,
    Computation
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

    StudioMode currentStudio() const { return m_currentStudio; }
    void setStudio(StudioMode mode);

public slots:
    void onNewDocument();
    void onOpenDocument();
    void onSaveDocument();
    void onSaveDocumentAs();
    void onCloseTab(int index);
    void onCurrentTabChanged(int index);
    void onExportMol();
    void onExportSmiles();
    void onExportSvg();
    void onExportPng();
    void onExportPdf();
    void onImportSmiles();
    void onCleanStructure2D();
    void onCheckStructure();
    void onShow3DConformer();
    void onShowPeriodicTable();
    void onShowAnalysis();
    void onShowPreferences();
    void onShowAbout();
    void onShowHotkeysCheatSheet();
    void onShowShortcutsCheatSheet();
    void onLoadDoxorubicinSample();
    void onLoadCaffeineSample();
    void onToggleTheme(bool dark);
    void onUpdateProperties();
    void onCanvasToolChanged(CanvasTool tool);
    void onCanvasZoomChanged(double zoom);
    void onCanvasCoordinates(const QPointF &pos);
    void onCanvasTrackingInfo(const QPointF &pos, const QPointF &delta, double angle, double dist);
    void onCanvasSelectionBoundsChanged(const QRectF &bounds);
    void onPasteChemicalProperties();
    void onPasteAnalysisReport();
    void onShowChemicalPropertiesReport();
    void onStructureToName();
    void onNameToStructure();
    void onSearchDatabases();
    void onOpenSpectroscopyStudio();
    void onOpenTlcStudio();
    void onOpenMechanismStudio();
    void onOpenMarkushStudio();
    void onOpenOrbitalStudio();
    void onAlignReactionScheme();
    void onOpenHelmEditor();
    void onOpenStructureLibrary();
    void onOpenComputationalChemistryStudio();
    void onCalculateStereochemistry();
    void onPaintColor(const QColor &color);

    // Expandable ChemDraw Palettes
    ChemDrawExpandablePalette *bondPalette() const { return m_bondPalette; }
    ChemDrawExpandablePalette *arrowPalette() const { return m_arrowPalette; }
    ChemDrawExpandablePalette *drawingPalette() const { return m_drawingPalette; }
    ChemDrawExpandablePalette *ringPalette() const { return m_ringPalette; }
    ChemDrawExpandablePalette *selectionPalette() const { return m_selectionPalette; }
    ChemDrawExpandablePalette *symbolPalette() const { return m_symbolPalette; }
    ChemDrawExpandablePalette *bioPalette() const { return m_bioPalette; }
    ChemDrawExpandablePalette *orbitalPalette() const { return m_orbitalPalette; }
    ChemDrawExpandablePalette *bracketPalette() const { return m_bracketPalette; }
    ChemDrawExpandablePalette *queryPalette() const { return m_queryPalette; }
    ChemDrawExpandablePalette *advancedPalette() const { return m_advancedPalette; }
    ChemDrawExpandablePalette *templatesPalette() const { return m_templatesPalette; }
    QMap<CanvasTool, ChemDrawToolButton*> mainToolButtons() const { return m_mainToolButtons; }
    void selectMainTool(CanvasTool tool);
    ChemCanvas* currentCanvas() const;

private:
    void openDatabaseSearch(const QString &provider);
    void refreshLayersPanel();
    const Molecule *focusedMolecule() const;
    QTabWidget *m_tabWidget{nullptr};

    // ChemDraw Toolbars
    QToolBar *m_mainToolsPalette{nullptr};    // 2-column vertical "Tools" toolbar
    ChemDrawExpandablePalette *m_bondPalette{nullptr};
    ChemDrawExpandablePalette *m_arrowPalette{nullptr};
    ChemDrawExpandablePalette *m_drawingPalette{nullptr};
    ChemDrawExpandablePalette *m_ringPalette{nullptr};
    ChemDrawExpandablePalette *m_selectionPalette{nullptr};
    ChemDrawExpandablePalette *m_symbolPalette{nullptr};
    ChemDrawExpandablePalette *m_bioPalette{nullptr};
    ChemDrawExpandablePalette *m_orbitalPalette{nullptr};
    ChemDrawExpandablePalette *m_bracketPalette{nullptr};
    ChemDrawExpandablePalette *m_queryPalette{nullptr};
    ChemDrawExpandablePalette *m_advancedPalette{nullptr};
    ChemDrawExpandablePalette *m_templatesPalette{nullptr};
    QMap<CanvasTool, ChemDrawToolButton*> m_mainToolButtons;
    QToolBar *m_generalToolBar{nullptr};      // General toolbar (New, Open, Save, Print...)
    QToolBar *m_magnificationToolBar{nullptr};// Magnification controls (Zoom dropdown, + / -)
    QToolBar *m_styleToolBar{nullptr};        // Style / Text Formatting toolbar (Font, Size, Align, B, I, U, CH2, X2, X2, Color)
    QToolBar *m_objectToolBar{nullptr};       // Object toolbar (Align, Distribute, Flip, Rotate, Group...)
    QToolBar *m_structureToolBar{nullptr};    // Structure toolbar (Clean 2D, Check, 3D, NMR...)
    QToolBar *m_bioDrawToolBar{nullptr};      // BioDraw toolbar (Glassware, Cell, DNA, Plasmid, Antibody...)
    QToolBar *m_biopolymerToolBar{nullptr};   // Biopolymer toolbar (AA, DNA, RNA monomer sequences)

    QButtonGroup *m_toolButtonGroup{nullptr};
    QComboBox *m_zoomCombo{nullptr};
    QFontComboBox *m_fontFamilyCombo{nullptr};
    QComboBox *m_fontSizeCombo{nullptr};
    QToolButton *m_colorSwatchBtn{nullptr};
    QComboBox *m_elementQuickCombo{nullptr};

    // ChemDraw Floating / Dockable Utility Windows
    QDockWidget *m_propertiesWindow{nullptr};    // "Chemical Properties" window
    QDockWidget *m_analysisWindow{nullptr};      // "Analysis" window
    QDockWidget *m_infoWindow{nullptr};          // "Info" window
    QDockWidget *m_periodicTableWindow{nullptr};  // "Periodic Table of the Elements" window
    QLabel *m_ptElementHeader{nullptr};
    QLabel *m_ptElementSub{nullptr};
    QDockWidget *m_characterMapWindow{nullptr};   // "Character Map" window
    QDockWidget *m_warningsDock{nullptr};        // "Chemical Warnings" dock
    QDockWidget *m_templatesDock{nullptr};       // "Templates" dock
    QDockWidget *m_databaseDock{nullptr};        // "Chemical Database" dock
    QDockWidget *m_tlcDock{nullptr};             // "TLC Inspector" dock
    QDockWidget *m_layersDock{nullptr};          // Document layers navigator
    QListWidget *m_layersList{nullptr};
    bool m_refreshingLayersList{false};

    // Chemical Properties window controls
    QMap<QString, QCheckBox*> m_propCheckBoxes;
    QMap<QString, QLabel*> m_propValueLabels;
    QPushButton *m_pastePropsBtn{nullptr};
    QPushButton *m_reportPropsBtn{nullptr};

    // Analysis window controls
    QCheckBox *m_chkFormula{nullptr};
    QCheckBox *m_chkExactMass{nullptr};
    QCheckBox *m_chkMolWeight{nullptr};
    QCheckBox *m_chkMz{nullptr};
    QCheckBox *m_chkElemAnalysis{nullptr};
    QLabel *m_valFormula{nullptr};
    QLabel *m_valExactMass{nullptr};
    QLabel *m_valMolWeight{nullptr};
    QLabel *m_valMz{nullptr};
    QLabel *m_valElemAnalysis{nullptr};
    QSpinBox *m_analysisDecimalsSpin{nullptr};
    QPushButton *m_pasteAnalysisBtn{nullptr};

    // Info window controls
    QLabel *m_infoCursorX{nullptr};
    QLabel *m_infoCursorY{nullptr};
    QLabel *m_infoCursorDx{nullptr};
    QLabel *m_infoCursorDy{nullptr};
    QLabel *m_infoSelX{nullptr};
    QLabel *m_infoSelY{nullptr};
    QLabel *m_infoSelWidth{nullptr};
    QLabel *m_infoSelHeight{nullptr};
    QLabel *m_infoTrackAngle{nullptr};
    QLabel *m_infoTrackDistance{nullptr};

    // Validation & templates widgets
    QListWidget *m_warningsList{nullptr};
    QLineEdit *m_smilesInput{nullptr};
    QSpinBox *m_tlcLanesSpin{nullptr};
    QCheckBox *m_tlcUvCheck{nullptr};
    QDoubleSpinBox *m_tlcRfSpin{nullptr};

    // Status bar widgets
    QLabel *m_statusActionTipLabel{nullptr};
    QLabel *m_statusToolLabel{nullptr};
    QLabel *m_statusCoordsLabel{nullptr};
    QLabel *m_statusCountsLabel{nullptr};
    QLabel *m_statusZoomLabel{nullptr};
    QSlider *m_statusZoomSlider{nullptr};
    bool m_updatingZoomUi{false};

    bool m_isDarkTheme{false};
    StudioMode m_currentStudio{StudioMode::Drawing};

    QToolBar *m_headerBar{nullptr};
    QButtonGroup *m_studioButtonGroup{nullptr};
    QLineEdit *m_omniSearchInput{nullptr};

    void setupMenus();
    void setupHeaderBar();
    void setupGeneralToolBar();
    void setupMagnificationToolBar();
    void setupStyleToolBar();
    void setupObjectToolBar();
    void setupStructureToolBar();
    void setupBioDrawToolBar();
    void setupBiopolymerToolBar();
    void setupMainToolsPalette();
    void setupUtilityWindows();
    void setupStatusBar();
    void applyTheme(bool dark);

    void addCanvasTab(ChemCanvas *canvas, const QString &title = "Untitled Document-1");
    void updateWindowTitle();

    // Helper to calculate all 15 ChemDraw chemical properties
    QMap<QString, QString> calculateChemicalProperties(const Molecule &mol);
    QString formatAnalysisText(const Molecule &mol, int decimals);
};

} // namespace MolForge
