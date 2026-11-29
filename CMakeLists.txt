# LiveLily-part: the part of an instrument (or a few) of LiveLily's score, for a performer to sight-read, with LiveLily's own code
# (its Session, and the score of its Views, see doc/migration_inventory.md), in a JUCE window
#   cmake -B build && cmake --build build
# LiveLily is fetched at a fixed commit, or built from a local clone with -DLIVELILY_DIR=path (e.g. ~/Applications/LiveLily),
# where a change to LiveLily is in LiveLily-part at its next build; JUCE comes from LiveLily (fetched by it, or -DLIVELILY_JUCE_DIR=path)
# the program is built into bin/

cmake_minimum_required(VERSION 3.20)
project(LiveLilyPart LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release)
endif()

# LiveLily's libraries (livelily_core, livelily_platform_juce, livelily_juce_canvas), without Python
set(LIVELILY_PYO OFF)
set(LIVELILY_DIR "" CACHE PATH "A clone of LiveLily to build with, instead of fetching LiveLily")
if(LIVELILY_DIR)
	add_subdirectory("${LIVELILY_DIR}" "${CMAKE_BINARY_DIR}/livelily" EXCLUDE_FROM_ALL)
else()
	include(FetchContent)
	FetchContent_Declare(livelily GIT_REPOSITORY https://github.com/alexdrymonitis/LiveLily.git
		GIT_TAG c62f72173e438f75e9cd19a0438c5d4e3813327d)
	FetchContent_MakeAvailable(livelily)
endif()
# LiveLily's resources (the fonts of the score), from its sources, for now (see doc/migration_inventory.md, step 7)
get_target_property(livelily_source_dir livelily_core SOURCE_DIR)

juce_add_gui_app(livelily_part PRODUCT_NAME "LiveLily-part" COMPANY_NAME "LiveLily" VERSION 0.2)
target_sources(livelily_part PRIVATE app/main.cpp app/part_component.cpp app/part_app.cpp app/part_clock.cpp)
target_include_directories(livelily_part PRIVATE app)
target_compile_definitions(livelily_part PRIVATE LIVELILY_RESOURCES_DIR="${livelily_source_dir}/resources")
target_link_libraries(livelily_part PRIVATE livelily_core livelily_platform_juce livelily_juce_canvas juce::juce_recommended_config_flags)
set_target_properties(livelily_part PROPERTIES OUTPUT_NAME livelily_part RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin")
foreach(config ${CMAKE_CONFIGURATION_TYPES})
	string(TOUPPER ${config} CONFIG)
	set_target_properties(livelily_part PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${CONFIG} "${PROJECT_SOURCE_DIR}/bin")
endforeach()
