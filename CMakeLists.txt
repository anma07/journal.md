cmake_minimum_required(VERSION 3.21)
project(Journal LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(journal src/main.cpp)
target_compile_features(journal PRIVATE cxx_std_20)
set_target_properties(journal PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(journal PRIVATE Qt6::Quick)

set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
qt_add_qml_module(journal
    URI Journal
    QML_FILES qml/Main.qml
)
