#######################################################################
#
cmake_minimum_required(VERSION 3.28)
project (robobrawl_control)

# get the CoreDX DDS config:
include( ../cmake/coredx.cmake )

# build the TMS core libraries:
# add_subdirectory( ../robobrawl s./robobrawl )


########################################################################
# Imgui setup (shared with control_app, external/imgui is not checked in)

set(IMGUI_DIR "${CMAKE_CURRENT_LIST_DIR}/../control_app/external/imgui")

if(NOT EXISTS ${IMGUI_DIR}/imgui.cpp)
  message(FATAL_ERROR "Dear ImGui not found, run: git clone https://github.com/ocornut/imgui ${IMGUI_DIR}")
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED) # apt install libglfw3-dev

if(NOT TARGET imgui) # control_app makes the same one
  add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
  )
  target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
endif()

# copy font to build
file(COPY ${CMAKE_CURRENT_LIST_DIR}/../control_app/gui/font.ttf
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/ )
file(COPY ${CMAKE_CURRENT_LIST_DIR}/../control_app/gui/font.ttf
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/.. )

#######################################################################
#
# Here is an example application that implements a STORAGE device
# and utilizes the tms_interface library for the TMS implementation.
#
add_executable(button_app
  )

target_sources(button_app PUBLIC 
  main.cc
  init.cpp
  cleanup.cpp
  main_loop.cpp
  startup.cpp
  roles/button.cpp
  interface/gui.cpp
  interface/input.cpp
  interface/state_tree.cpp
  )

target_include_directories(button_app
  PUBLIC
  ${CMAKE_CURRENT_LIST_DIR}
  ${CMAKE_CURRENT_LIST_DIR}/../robobrawl
  )

target_link_libraries(button_app
  PUBLIC  robobrawl_interface
  PRIVATE imgui glfw ${OPENGL_LIBRARIES} ${CMAKE_DL_LIBS}
  )

# make a copy of the QoS XML file in the current output directory
# [the app looks in current directory by default at runtime]
# TMS_COPY_QOS_XML_FILE( ${CMAKE_CURRENT_BINARY_DIR} APP_QOS_XML_FILE )
