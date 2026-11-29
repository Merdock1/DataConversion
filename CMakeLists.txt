# DataConversion - component definition.
#
# ESP-IDF: clone the repository into <project>/components/DataConversion and the
# build picks it up. The library does not use any Arduino API, so it does not
# need "REQUIRES arduino-esp32".
#
# Plain CMake: add_subdirectory(...) and link against DataConversion, or against
# the namespaced alias DataConversion::DataConversion.

if(ESP_PLATFORM)
    idf_component_register(
        SRCS "src/DataConversion.cpp"
        INCLUDE_DIRS "src"
    )
else()
    # Allows configuring the repository on its own (cmake -S . -B build) as well
    # as using it with add_subdirectory() or FetchContent.
    cmake_minimum_required(VERSION 3.14)
    project(DataConversion LANGUAGES CXX)

    add_library(DataConversion STATIC src/DataConversion.cpp)
    add_library(DataConversion::DataConversion ALIAS DataConversion)
    target_include_directories(DataConversion PUBLIC src)
    target_compile_features(DataConversion PUBLIC cxx_std_11)
endif()
