add_executable(PlotTest)

target_sources(PlotTest PRIVATE main.cpp)

target_link_libraries(PlotTest PRIVATE PlotLib Qt6::Widgets Qt6::Core Qt6::Gui)

install(TARGETS PlotTest
    RUNTIME DESTINATION bin
)

if(WIN32)
    # Find windeployqt
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS ${Qt6_DIR}/../../../bin)
    
    if(WINDEPLOYQT_EXECUTABLE)
        install(CODE "
            message(STATUS \"Deploying Qt dependencies using ${WINDEPLOYQT_EXECUTABLE}...\")
            execute_process(
                COMMAND \"${WINDEPLOYQT_EXECUTABLE}\"
                \"--dir\" \"\${CMAKE_INSTALL_PREFIX}/bin\"
                \"--compiler-runtime\"
                \"--no-translations\"
                \"--no-system-d3d-compiler\"
                \"--no-opengl-sw\"
                \"$<TARGET_FILE:PlotTest>\"
            )
        ")
    else()
        message(WARNING "windeployqt not found. Qt dependencies will not be installed.")
    endif()
endif()