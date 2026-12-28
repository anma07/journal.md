cmake_minimum_required(VERSION 3.21)
project(Journal LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(journal src/main.cpp)
target_compile_features(journal PRIVATE cxx_std_20)
set_target_properties(journal PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(journal PRIVATE Qt6::Quick)
target_include_directories(journal PRIVATE src)

set(journal_qml_files
    qml/Main.qml
    qml/WritingPage.qml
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
    URI Journal
    QML_FILES ${journal_qml_files}
)
