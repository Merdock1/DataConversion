# DataConversion - definicion de componente.
#
# ESP-IDF: clonar el repositorio en <proyecto>/components/DataConversion y el
# build lo toma solo. La libreria no usa ninguna API de Arduino, asi que no
# necesita "REQUIRES arduino-esp32".
#
# CMake comun: add_subdirectory(...) y linkear contra DataConversion.

if(ESP_PLATFORM)
    idf_component_register(
        SRCS "src/DataConversion.cpp"
        INCLUDE_DIRS "src"
    )
else()
    # Permite configurar el repositorio directamente (cmake -S . -B build),
    # ademas de usarlo con add_subdirectory() o FetchContent.
    cmake_minimum_required(VERSION 3.14)
    project(DataConversion LANGUAGES CXX)

    add_library(DataConversion STATIC src/DataConversion.cpp)
    target_include_directories(DataConversion PUBLIC src)
    target_compile_features(DataConversion PUBLIC cxx_std_11)
endif()
