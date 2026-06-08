# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\TankBattle_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\TankBattle_autogen.dir\\ParseCache.txt"
  "TankBattle_autogen"
  )
endif()
