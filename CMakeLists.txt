#----------------------------------------------------------------------------
# CubeSat radiation-shielding study (Geant4 11.x)
#----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.16...3.27)
project(CubeSatShielding LANGUAGES CXX)

option(WITH_GEANT4_UIVIS "Build with Geant4 UI and Vis drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

include(${Geant4_USE_FILE})

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

add_executable(cubesat_shield cubesat_shield.cc ${sources} ${headers})
target_include_directories(cubesat_shield PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(cubesat_shield ${Geant4_LIBRARIES})
target_compile_features(cubesat_shield PRIVATE cxx_std_17)

# Copy macros next to the executable so they can be run from the build folder.
file(GLOB macros RELATIVE ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/macros/*.mac)
foreach(_macro ${macros})
  configure_file(${PROJECT_SOURCE_DIR}/${_macro} ${PROJECT_BINARY_DIR}/${_macro} COPYONLY)
endforeach()
