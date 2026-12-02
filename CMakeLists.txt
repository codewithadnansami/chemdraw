cmake_minimum_required(VERSION 3.21)
project(MolForge VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Search Homebrew paths on macOS
if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew" "/opt/homebrew/opt/qtbase" "/opt/homebrew/opt/qtsvg" "/opt/homebrew/opt/rdkit")
    link_directories(/opt/homebrew/lib)
    if(EXISTS "/opt/homebrew/opt/qtsvg/lib/cmake/Qt6Svg")
        set(Qt6Svg_DIR "/opt/homebrew/opt/qtsvg/lib/cmake/Qt6Svg" CACHE PATH "Path to Qt6Svg" FORCE)
    endif()
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Gui Svg Network Sql Test Concurrent)

set(MOLFORGE_COMMON_SOURCES
    src/model/Atom.h
    src/model/Atom.cpp
    src/model/Bond.h
    src/model/Bond.cpp
    src/model/Molecule.h
    src/model/Molecule.cpp
    src/model/Reaction.h
    src/model/Reaction.cpp
    src/model/GraphicObject.h
    src/model/GraphicObject.cpp
    src/model/Document.h
    src/model/Document.cpp
    src/model/ChemicalAbbreviation.h
    src/model/ChemicalAbbreviation.cpp
    src/chemistry/PeriodicTable.h
    src/chemistry/PeriodicTable.cpp
    src/chemistry/ChemistryEngine.h
    src/chemistry/ChemistryEngine.cpp
    src/commands/UndoCommands.h
    src/commands/UndoCommands.cpp
    src/io/MolFileWriter.h
    src/io/MolFileWriter.cpp
    src/io/SvgExporter.h
    src/io/SvgExporter.cpp
    src/io/ImageExporter.h
    src/io/ImageExporter.cpp
    src/io/OpenBabelBridge.h
    src/io/OpenBabelBridge.cpp
    src/chemistry/OpsinBridge.h
    src/chemistry/OpsinBridge.cpp
    src/databases/ChemicalRecord.h
    src/databases/ChemicalDatabaseConnector.h
    src/databases/PubChemConnector.h
    src/databases/PubChemConnector.cpp
    src/databases/ZincDatabaseConnector.h
    src/databases/ZincDatabaseConnector.cpp
    src/databases/ChemblConnector.h
    src/databases/ChemblConnector.cpp
    src/databases/DatabaseRegistry.h
    src/databases/DatabaseRegistry.cpp
    src/chemistry/IupacNaming.h
    src/chemistry/IupacNaming.cpp
    src/spectroscopy/SpectrumData.h
    src/spectroscopy/SpectrumData.cpp
    src/spectroscopy/SpectrumPredictor.h
    src/spectroscopy/SpectrumPredictor.cpp
    src/spectroscopy/SpectralSimilarityEngine.h
    src/spectroscopy/SpectralSimilarityEngine.cpp
    src/spectroscopy/databases/SpectralDatabaseConnector.h
    src/spectroscopy/databases/SpectralDatabaseConnector.cpp
    src/spectroscopy/databases/NistWebBookConnector.h
    src/spectroscopy/databases/NistWebBookConnector.cpp
    src/spectroscopy/databases/MassBankConnector.h
    src/spectroscopy/databases/MassBankConnector.cpp
    src/spectroscopy/databases/GnpsConnector.h
    src/spectroscopy/databases/GnpsConnector.cpp
    src/spectroscopy/databases/NmrShiftDb2Connector.h
    src/spectroscopy/databases/NmrShiftDb2Connector.cpp
    src/spectroscopy/databases/SdbsConnector.h
    src/spectroscopy/databases/SdbsConnector.cpp
    src/spectroscopy/databases/SpectralFederationEngine.h
    src/spectroscopy/databases/SpectralFederationEngine.cpp
    src/tlc/TlcPlate.h
    src/tlc/TlcPlate.cpp
    src/mechanism/MechanismEngine.h
    src/mechanism/MechanismEngine.cpp
    src/orbitals/OrbitalEngine.h
    src/orbitals/OrbitalEngine.cpp
    src/structures/StructureLibrary.h
    src/structures/StructureLibrary.cpp
    src/biopolymers/BiopolymerEngine.h
    src/biopolymers/BiopolymerEngine.cpp
    src/chemistry/StereoEngine.h
    src/chemistry/StereoEngine.cpp
    src/computation/ComputationalTypes.h
    src/computation/ComputationalEngineBridge.h
    src/computation/ComputationalEngineBridge.cpp
    src/computation/SiriusBridge.h
    src/computation/SiriusBridge.cpp
    src/computation/RdkitSpectralCapability.h
    src/computation/RdkitSpectralCapability.cpp
    src/computation/NmrShiftDb2Engine.h
    src/computation/NmrShiftDb2Engine.cpp
    src/computation/XtbBridge.h
    src/computation/XtbBridge.cpp
    src/computation/Psi4Bridge.h
    src/computation/Psi4Bridge.cpp
    src/computation/NwchemBridge.h
    src/computation/NwchemBridge.cpp
    src/computation/ComputationEngineManager.h
    src/computation/ComputationEngineManager.cpp
    src/ui/ThemeManager.h
    src/ui/ThemeManager.cpp
)

set(MOLFORGE_APP_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/main.cpp
)

add_executable(MolForge ${MOLFORGE_APP_SOURCES})
target_include_directories(MolForge PRIVATE src)
target_link_libraries(MolForge PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Concurrent)

if(APPLE)
    set_target_properties(MolForge PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "MolForge"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.molforge.studio"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )
endif()

# Chemistry Backend: RDKit support
option(MOLFORGE_WITH_RDKIT "Enable RDKit chemoinformatics engine" ON)
if(MOLFORGE_WITH_RDKIT)
    find_package(RDKit CONFIG QUIET)
    if(RDKit_FOUND)
        message(STATUS "Found RDKit chemoinformatics engine: ${RDKit_DIR}")
        target_compile_definitions(MolForge PRIVATE MOLFORGE_WITH_RDKIT=1)
        target_link_libraries(MolForge PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        message(STATUS "RDKit not found via find_package; attempting direct library link...")
        find_path(RDKIT_INCLUDE_DIR rdkit/GraphMol/GraphMol.h PATHS /opt/homebrew/opt/rdkit/include /usr/local/include)
        if(RDKIT_INCLUDE_DIR)
            message(STATUS "Found RDKit headers at ${RDKIT_INCLUDE_DIR}")
            target_compile_definitions(MolForge PRIVATE MOLFORGE_WITH_RDKIT=1)
            target_include_directories(MolForge PRIVATE ${RDKIT_INCLUDE_DIR})
            target_link_directories(MolForge PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
            target_link_libraries(MolForge PRIVATE
                RDKitGraphMol
                RDKitSmilesParse
                RDKitDepictor
                RDKitSubstructMatch
                RDKitDistGeomHelpers
                RDKitRDGeneral
                RDKitFileParsers
                RDKitRDInchiLib
            )
            set(RDKit_FOUND TRUE)
        else()
            message(WARNING "RDKit not found. Using MolForge native chemistry engine.")
        endif()
    endif()
endif()

# Automated Test Suite
add_executable(molforge_tests
    ${MOLFORGE_COMMON_SOURCES}
    tests/test_chemistry.cpp
)
target_include_directories(molforge_tests PRIVATE src)
target_link_libraries(molforge_tests PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_tests PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_tests PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_tests PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_tests PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_tests PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()

enable_testing()
add_test(NAME ChemicalTestSuite COMMAND molforge_tests)

# UI Automated Integration Test
set(MOLFORGE_UI_TEST_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    tests/test_ui.cpp
)

add_executable(molforge_ui_test ${MOLFORGE_UI_TEST_SOURCES})
target_include_directories(molforge_ui_test PRIVATE src)
target_link_libraries(molforge_ui_test PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_ui_test PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_ui_test PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_ui_test PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_ui_test PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_ui_test PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME UiTestSuite COMMAND molforge_ui_test)

# Real GUI Acceptance Suite (Phase 3.3-D)
set(MOLFORGE_GUI_ACCEPTANCE_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/tlc/TlcPlate.h
    src/tlc/TlcPlate.cpp
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    tests/test_gui_acceptance.cpp
)

add_executable(molforge_gui_acceptance ${MOLFORGE_GUI_ACCEPTANCE_SOURCES})
target_include_directories(molforge_gui_acceptance PRIVATE src)
target_link_libraries(molforge_gui_acceptance PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_gui_acceptance PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_gui_acceptance PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_gui_acceptance PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_gui_acceptance PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_gui_acceptance PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME GuiAcceptanceTestSuite COMMAND molforge_gui_acceptance)

# Milestone 1 Comprehensive Audit Suite
set(MOLFORGE_AUDIT_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    tests/audit_milestone1.cpp
)

add_executable(molforge_audit ${MOLFORGE_AUDIT_SOURCES})
target_include_directories(molforge_audit PRIVATE src)
target_link_libraries(molforge_audit PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_audit PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_audit PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_audit PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_audit PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_audit PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME AuditTestSuite COMMAND molforge_audit)

# Milestone 2 Advanced Canvas & Object Manipulation Test Suite
set(MOLFORGE_M2_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    tests/test_milestone2.cpp
)

add_executable(molforge_m2_test ${MOLFORGE_M2_SOURCES})
target_include_directories(molforge_m2_test PRIVATE src)
target_link_libraries(molforge_m2_test PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_m2_test PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_m2_test PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_m2_test PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_m2_test PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_m2_test PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME Milestone2TestSuite COMMAND molforge_m2_test)

# Master Chemical Intelligence & Scientific Features Verification Suite
set(MOLFORGE_INTELLIGENCE_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    tests/test_intelligence.cpp
)

add_executable(molforge_intelligence_test ${MOLFORGE_INTELLIGENCE_SOURCES})
target_include_directories(molforge_intelligence_test PRIVATE src)
target_link_libraries(molforge_intelligence_test PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_intelligence_test PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_intelligence_test PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_intelligence_test PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_intelligence_test PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_intelligence_test PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME IntelligenceTestSuite COMMAND molforge_intelligence_test)

# -----------------------------------------------------------------------------
# PALETTE REDESIGN & FUNCTIONAL TEST SUITE
# -----------------------------------------------------------------------------
set(MOLFORGE_PALETTE_TEST_SOURCES
    ${MOLFORGE_COMMON_SOURCES}
    src/tlc/TlcPlate.h
    src/tlc/TlcPlate.cpp
    src/canvas/ChemCanvas.h
    src/canvas/ChemCanvas.cpp
    src/dialogs/PeriodicTableDialog.h
    src/dialogs/PeriodicTableDialog.cpp
    src/dialogs/AnalysisDialog.h
    src/dialogs/AnalysisDialog.cpp
    src/dialogs/Conformer3DDialog.h
    src/dialogs/Conformer3DDialog.cpp
    src/dialogs/PreferencesDialog.h
    src/dialogs/PreferencesDialog.cpp
    src/dialogs/InsertStructureDialog.h
    src/dialogs/InsertStructureDialog.cpp
    src/dialogs/IupacNameDialog.h
    src/dialogs/IupacNameDialog.cpp
    src/dialogs/ChemicalDatabaseDialog.h
    src/dialogs/ChemicalDatabaseDialog.cpp
    src/dialogs/SpectroscopyDialog.h
    src/dialogs/SpectroscopyDialog.cpp
    src/dialogs/TlcPlateDialog.h
    src/dialogs/TlcPlateDialog.cpp
    src/dialogs/BondPropertiesDialog.h
    src/dialogs/BondPropertiesDialog.cpp
    src/dialogs/StructureCheckerDialog.h
    src/dialogs/StructureCheckerDialog.cpp
    src/dialogs/MechanismDialog.h
    src/dialogs/MechanismDialog.cpp
    src/dialogs/MarkushStructureDialog.h
    src/dialogs/MarkushStructureDialog.cpp
    src/dialogs/OrbitalStudioDialog.h
    src/dialogs/OrbitalStudioDialog.cpp
    src/dialogs/HelmEditorDialog.h
    src/dialogs/HelmEditorDialog.cpp
    src/dialogs/StructureLibraryDialog.h
    src/dialogs/StructureLibraryDialog.cpp
    src/dialogs/ComputationalChemistryDialog.h
    src/dialogs/ComputationalChemistryDialog.cpp
    src/ui/ChemDrawIcons.h
    src/ui/ChemDrawIcons.cpp
    src/ui/ToolRegistry.h
    src/ui/ToolRegistry.cpp
    src/ui/ToolPalettePopup.h
    src/ui/ToolPalettePopup.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    tests/test_palette_redesign.cpp
)

add_executable(molforge_palette_test ${MOLFORGE_PALETTE_TEST_SOURCES})
target_include_directories(molforge_palette_test PRIVATE src)
target_link_libraries(molforge_palette_test PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_palette_test PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_palette_test PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_palette_test PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_palette_test PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_palette_test PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME PaletteRedesignTestSuite COMMAND molforge_palette_test)

# Milestone 3.5 Graph Invariants & Merging Test Target
set(MOLFORGE_GRAPH_TEST_SOURCES ${MOLFORGE_PALETTE_TEST_SOURCES})
list(REMOVE_ITEM MOLFORGE_GRAPH_TEST_SOURCES tests/test_palette_redesign.cpp)
list(APPEND MOLFORGE_GRAPH_TEST_SOURCES tests/test_graph_invariants.cpp)

add_executable(molforge_graph_test ${MOLFORGE_GRAPH_TEST_SOURCES})
target_include_directories(molforge_graph_test PRIVATE src)
target_link_libraries(molforge_graph_test PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_graph_test PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_graph_test PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_graph_test PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_graph_test PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_graph_test PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME GraphInvariantsTestSuite COMMAND molforge_graph_test)

# Milestone 3.5 Real GUI Acceptance Target
set(MOLFORGE_GUI_M3_5_SOURCES ${MOLFORGE_PALETTE_TEST_SOURCES})
list(REMOVE_ITEM MOLFORGE_GUI_M3_5_SOURCES tests/test_palette_redesign.cpp)
list(APPEND MOLFORGE_GUI_M3_5_SOURCES tests/gui_acceptance_milestone3_5.cpp)

add_executable(molforge_gui_m3_5 ${MOLFORGE_GUI_M3_5_SOURCES})
target_include_directories(molforge_gui_m3_5 PRIVATE src)
target_link_libraries(molforge_gui_m3_5 PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_gui_m3_5 PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_gui_m3_5 PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_gui_m3_5 PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_gui_m3_5 PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_gui_m3_5 PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()

# Milestone 3.6 Real GUI Acceptance Target
set(MOLFORGE_GUI_M3_6_SOURCES ${MOLFORGE_PALETTE_TEST_SOURCES})
list(REMOVE_ITEM MOLFORGE_GUI_M3_6_SOURCES tests/test_palette_redesign.cpp)
list(APPEND MOLFORGE_GUI_M3_6_SOURCES tests/gui_acceptance_milestone3_6.cpp)

add_executable(molforge_gui_m3_6 ${MOLFORGE_GUI_M3_6_SOURCES})
target_include_directories(molforge_gui_m3_6 PRIVATE src)
target_link_libraries(molforge_gui_m3_6 PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_gui_m3_6 PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_gui_m3_6 PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_gui_m3_6 PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_gui_m3_6 PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_gui_m3_6 PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()

# Forensic Diagnosis Target
set(MOLFORGE_FORENSIC_SOURCES ${MOLFORGE_PALETTE_TEST_SOURCES})
list(REMOVE_ITEM MOLFORGE_FORENSIC_SOURCES tests/test_palette_redesign.cpp)
list(APPEND MOLFORGE_FORENSIC_SOURCES tests/forensic_diagnosis.cpp)

add_executable(molforge_forensic_diag ${MOLFORGE_FORENSIC_SOURCES})
target_include_directories(molforge_forensic_diag PRIVATE src)
target_link_libraries(molforge_forensic_diag PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_forensic_diag PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_forensic_diag PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_forensic_diag PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_forensic_diag PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_forensic_diag PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()

# Usability & Recovery Test Target
set(MOLFORGE_USABILITY_TEST_SOURCES ${MOLFORGE_PALETTE_TEST_SOURCES})
list(REMOVE_ITEM MOLFORGE_USABILITY_TEST_SOURCES tests/test_palette_redesign.cpp)
list(APPEND MOLFORGE_USABILITY_TEST_SOURCES tests/test_usability_recovery.cpp)

add_executable(molforge_usability_test ${MOLFORGE_USABILITY_TEST_SOURCES})
target_include_directories(molforge_usability_test PRIVATE src)
target_link_libraries(molforge_usability_test PRIVATE Qt6::Widgets Qt6::Gui Qt6::Svg Qt6::Network Qt6::Sql Qt6::Test Qt6::Concurrent)
if(RDKit_FOUND)
    target_compile_definitions(molforge_usability_test PRIVATE MOLFORGE_WITH_RDKIT=1)
    if(TARGET RDKit::GraphMol)
        target_link_libraries(molforge_usability_test PRIVATE
            RDKit::GraphMol
            RDKit::SmilesParse
            RDKit::Depictor
            RDKit::SubstructMatch
            RDKit::DistGeomHelpers
            RDKit::RDGeneral
            RDKit::FileParsers
            RDKit::RDInchiLib
        )
    else()
        target_include_directories(molforge_usability_test PRIVATE ${RDKIT_INCLUDE_DIR})
        target_link_directories(molforge_usability_test PRIVATE /opt/homebrew/opt/rdkit/lib /usr/local/lib)
        target_link_libraries(molforge_usability_test PRIVATE
            RDKitGraphMol
            RDKitSmilesParse
            RDKitDepictor
            RDKitSubstructMatch
            RDKitDistGeomHelpers
            RDKitRDGeneral
            RDKitFileParsers
        )
    endif()
endif()
add_test(NAME UsabilityTestSuite COMMAND molforge_usability_test)
add_test(NAME GuiAcceptance36TestSuite COMMAND molforge_gui_m3_6)

if(RDKit_FOUND)
    foreach(target MolForge molforge_ui_test molforge_gui_acceptance molforge_audit
                   molforge_m2_test molforge_intelligence_test molforge_palette_test
                   molforge_graph_test molforge_gui_m3_5 molforge_gui_m3_6
                   molforge_forensic_diag molforge_usability_test)
        if(TARGET ${target})
            if(TARGET RDKit::Descriptors)
                target_link_libraries(${target} PRIVATE RDKit::Descriptors)
            else()
                target_link_libraries(${target} PRIVATE RDKitDescriptors)
            endif()
        endif()
    endforeach()
endif()

# Packaging and Installation
install(TARGETS MolForge RUNTIME DESTINATION bin BUNDLE DESTINATION .)

set(CPACK_PACKAGE_NAME "MolForge")
set(CPACK_PACKAGE_VENDOR "MolForge Scientific")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "MolForge — Chemical Drawing Studio")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;ZIP")
endif()
include(CPack)
