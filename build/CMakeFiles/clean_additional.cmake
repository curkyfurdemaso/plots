# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "PlotLib\\CMakeFiles\\PlotLib_autogen.dir\\AutogenUsed.txt"
  "PlotLib\\CMakeFiles\\PlotLib_autogen.dir\\ParseCache.txt"
  "PlotLib\\PlotLib_autogen"
  "PlotTest\\CMakeFiles\\PlotTest_autogen.dir\\AutogenUsed.txt"
  "PlotTest\\CMakeFiles\\PlotTest_autogen.dir\\ParseCache.txt"
  "PlotTest\\PlotTest_autogen"
  )
endif()
