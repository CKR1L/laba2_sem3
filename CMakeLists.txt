cmake_minimum_required(VERSION 3.16)

project(laba2 VERSION 0.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(applaba2
    main.cpp
)

qt_add_qml_module(applaba2
    URI laba2
    QML_FILES
        Main.qml
        RESOURCES README.md
        SOURCES AlphaPtr.h
        SOURCES BinaryTree.h
        SOURCES UnqPtr.h
        SOURCES Sequence.h
        SOURCES DynamicArray.h
        SOURCES exception_array.h
        SOURCES TreeException.h
        SOURCES Test.h
        SOURCES Test.cpp
        SOURCES AppBackend.h
        SOURCES AppBackend.cpp
        SOURCES AlphabeticalIndexTest.h
        SOURCES AlphabeticalIndexTest.cpp
        SOURCES Histogram.h
        SOURCES AVLTree.h
        SOURCES benchmark.h
        SOURCES AVLTree_test.h
        SOURCES AVLTree_test.cpp
        SOURCES Histogram_test.h
        SOURCES Histogram_test.cpp
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(applaba2 PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.applaba2
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(applaba2
    PRIVATE Qt6::Quick
)

install(TARGETS applaba2
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
