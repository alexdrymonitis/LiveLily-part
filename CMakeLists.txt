# LiveLily-part: the part of an instrument (or a few) of LiveLily's score, for a performer to sight-read, with LiveLily's own code
# (its Session, and the score of its Views, see doc/migration_inventory.md), in a JUCE window
#   cmake -B build && cmake --build build
# LiveLily is fetched at a fixed commit, or built from a local clone with -DLIVELILY_DIR=path (e.g. ~/Applications/LiveLily),
# where a change to LiveLily is in LiveLily-part at its next build; JUCE comes from LiveLily (fetched by it, or -DLIVELILY_JUCE_DIR=path)
# the program is built into bin/, with the fonts of LiveLily it draws with in bin/resources (in the app bundle on macOS)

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
		GIT_TAG 8392d64bae5f355ff873e38d0e89d773e016e7ba)
	FetchContent_MakeAvailable(livelily)
endif()
# LiveLily's sources, for the fonts LiveLily-part draws with
get_target_property(livelily_source_dir livelily_core SOURCE_DIR)

# its logo, LiveLily's in black on white (images/livelily_part_logo.png): the icon of the app on macOS and Windows
# and of its window on every system (see MainWindow in app/main.cpp), from the binary data it is built with
juce_add_gui_app(livelily_part PRODUCT_NAME "LiveLily-part" COMPANY_NAME "LiveLily" VERSION 0.2
	ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/images/livelily_part_logo.png")
juce_add_binary_data(livelily_part_data SOURCES images/livelily_part_logo.png)
target_sources(livelily_part PRIVATE app/main.cpp app/part_component.cpp app/part_app.cpp app/part_clock.cpp)
target_include_directories(livelily_part PRIVATE app)
target_link_libraries(livelily_part PRIVATE livelily_core livelily_platform_juce livelily_juce_canvas livelily_part_data juce::juce_recommended_config_flags)
set_target_properties(livelily_part PROPERTIES OUTPUT_NAME livelily_part RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin")
foreach(config ${CMAKE_CONFIGURATION_TYPES})
	string(TOUPPER ${config} CONFIG)
	set_target_properties(livelily_part PROPERTIES RUNTIME_OUTPUT_DIRECTORY_${CONFIG} "${PROJECT_SOURCE_DIR}/bin")
endforeach()
# the fonts of LiveLily the score draws with (Bravura and Liberation Serif, with their licenses), next to the program, where it finds them
# (resources/, see LiveLily's src/paths.h), or in the app bundle on macOS (Contents/Resources)
if(APPLE)
	set(livelily_part_fonts "$<TARGET_BUNDLE_CONTENT_DIR:livelily_part>/Resources/fonts")
else()
	set(livelily_part_fonts "$<TARGET_FILE_DIR:livelily_part>/resources/fonts")
endif()
add_custom_command(TARGET livelily_part POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E make_directory "${livelily_part_fonts}"
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"${livelily_source_dir}/resources/fonts/Bravura.otf" "${livelily_source_dir}/resources/fonts/Bravura-LICENSE.txt"
		"${livelily_source_dir}/resources/fonts/LiberationSerif-Regular.ttf" "${livelily_source_dir}/resources/fonts/LiberationSerif-LICENSE.txt"
		"${livelily_part_fonts}")
