cmake_minimum_required(VERSION 3.21)
project(Journal LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick)
find_package(PkgConfig REQUIRED)
pkg_check_modules(Yaml REQUIRED IMPORTED_TARGET yaml-0.1)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(journal src/main.cpp)
target_compile_features(journal PRIVATE cxx_std_20)
set_target_properties(journal PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(journal PRIVATE Qt6::Quick PkgConfig::Yaml)
target_include_directories(journal PRIVATE src src/core src/models)

set(journal_qml_files
    qml/Main.qml
    qml/WritingPage.qml
    qml/FindPage.qml
    qml/NotebookSidebar.qml
    qml/MarkdownPreview.qml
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
        src/ImageInput.h src/ImageInput.cpp src/storage/ImageStore.h src/storage/ImageStore.cpp
        src/models/EntryModel.cpp src/models/EntryModel.h src/storage/EntryStore.cpp src/storage/EntryStore.h
        src/core/JournalController.h src/core/JournalController.cpp src/core/Notebook.h
        src/models/NotebookModel.h src/models/NotebookModel.cpp
        src/storage/NotebookStore.h src/storage/NotebookStore.cpp
    URI Journal
    QML_FILES ${journal_qml_files}
)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_notebooks
        tests/tst_notebooks.cpp
        src/core/JournalController.cpp
        src/models/NotebookModel.cpp
        src/storage/NotebookStore.cpp
    )
    target_include_directories(tst_notebooks PRIVATE src)
    target_compile_features(tst_notebooks PRIVATE cxx_std_20)
    target_link_libraries(tst_notebooks PRIVATE Qt6::Quick Qt6::Test)
    add_test(NAME notebooks COMMAND tst_notebooks)
    qt_add_executable(tst_entries tests/tst_entries.cpp src/models/EntryModel.cpp src/storage/EntryStore.cpp)
    target_include_directories(tst_entries PRIVATE src)
    target_compile_features(tst_entries PRIVATE cxx_std_20)
    target_link_libraries(tst_entries PRIVATE Qt6::Quick Qt6::Test PkgConfig::Yaml)
    add_test(NAME entries COMMAND tst_entries)
    qt_add_executable(tst_images tests/tst_images.cpp src/ImageInput.cpp src/storage/ImageStore.cpp)
    target_include_directories(tst_images PRIVATE src)
    target_compile_features(tst_images PRIVATE cxx_std_20)
    target_link_libraries(tst_images PRIVATE Qt6::Quick Qt6::Test)
    add_test(NAME images COMMAND tst_images -platform offscreen)
endif()
