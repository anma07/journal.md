cmake_minimum_required(VERSION 3.21)
project(Journal LANGUAGES CXX)

include(GNUInstallDirs)
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick)
find_package(LibArchive REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(Yaml REQUIRED IMPORTED_TARGET yaml-0.1)
pkg_check_modules(Cmark REQUIRED IMPORTED_TARGET libcmark)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(journal src/main.cpp)
set(journal_id io.github.anma07.journal)
qt_add_resources(journal artwork
    PREFIX "/"
    BASE packaging
    FILES packaging/${journal_id}.svg
)
target_compile_features(journal PRIVATE cxx_std_20)
set_target_properties(journal PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(journal PRIVATE Qt6::Quick PkgConfig::Yaml PkgConfig::Cmark LibArchive::LibArchive)
target_include_directories(journal PRIVATE src src/core src/models src/editor)

set(journal_qml_files
    qml/Main.qml
    qml/WritingPage.qml
    qml/FindPage.qml
    qml/FlatButton.qml
    qml/MonthPicker.qml
    qml/EntryDateDialog.qml
    qml/NotebookSidebar.qml
    qml/Theme.qml
    qml/NotebookIcon.qml
)
foreach(file IN LISTS journal_qml_files)
    get_filename_component(filename "${file}" NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS "${filename}")
endforeach()
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(journal
    SOURCES src/MarkdownFiles.h src/MarkdownFiles.cpp src/EditorCommands.h
        src/editor/LiveMarkdown.h src/editor/LiveMarkdown.cpp
        src/ImageInput.h src/ImageInput.cpp src/storage/ImageStore.h src/storage/ImageStore.cpp
        src/models/EntryModel.cpp src/models/EntryModel.h src/storage/EntryStore.cpp src/storage/EntryStore.h
        src/core/JournalController.h src/core/JournalController.cpp src/core/Notebook.h
        src/models/NotebookModel.h src/models/NotebookModel.cpp
        src/storage/NotebookStore.h src/storage/NotebookStore.cpp
        src/storage/NotebookArchive.h src/storage/NotebookArchive.cpp
    URI Journal
    QML_FILES ${journal_qml_files}
)

install(TARGETS journal RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES packaging/${journal_id}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/${journal_id}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    install(FILES packaging/${journal_id}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${journal_id})

    option(JOURNAL_APPIMAGE "Bundle dependencies for the AppImage staging directory" OFF)
    if(JOURNAL_APPIMAGE)
        include(packaging/AppImage.cmake)
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    function(journal_test name)
        add_executable(tst_${name} tests/tst_${name}.cpp ${ARGN})
        target_include_directories(tst_${name} PRIVATE src)
        target_compile_features(tst_${name} PRIVATE cxx_std_20)
        target_link_libraries(tst_${name} PRIVATE Qt6::Quick Qt6::Test)
        add_test(NAME ${name} COMMAND tst_${name})
    endfunction()

    journal_test(notebooks
        src/core/JournalController.cpp
        src/models/NotebookModel.cpp
        src/storage/NotebookStore.cpp
        src/storage/NotebookArchive.cpp
        src/storage/EntryStore.cpp
    )
    target_link_libraries(tst_notebooks PRIVATE LibArchive::LibArchive PkgConfig::Yaml)
    journal_test(entries src/models/EntryModel.cpp src/storage/EntryStore.cpp)
    target_link_libraries(tst_entries PRIVATE PkgConfig::Yaml)
    journal_test(markdown src/MarkdownFiles.cpp src/storage/EntryStore.cpp)
    target_link_libraries(tst_markdown PRIVATE PkgConfig::Yaml)
    journal_test(images src/ImageInput.cpp src/storage/ImageStore.cpp)
    journal_test(livemarkdown src/editor/LiveMarkdown.cpp)
    target_link_libraries(tst_livemarkdown PRIVATE PkgConfig::Cmark)
    set_tests_properties(images livemarkdown PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
