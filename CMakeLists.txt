cmake_minimum_required(VERSION 3.19)
project(ConvexPolygonUnion LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(ConvexPolygonUnion
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    convex_ops.cpp
    convex_ops.h
)

target_link_libraries(ConvexPolygonUnion
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS ConvexPolygonUnion
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ConvexPolygonUnion
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})