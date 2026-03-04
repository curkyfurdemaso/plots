add_library(PlotLib STATIC)

target_include_directories(PlotLib PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

target_sources(PlotLib PRIVATE
    PlotWidget.cpp
    SplineMath.cpp
)

target_sources(PlotLib PUBLIC FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES
        PlotWidget.h
        SplineMath.h
        PlotData.h
)

target_link_libraries(PlotLib PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets opengl32)

install(TARGETS PlotLib
    FILE_SET HEADERS DESTINATION include
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)