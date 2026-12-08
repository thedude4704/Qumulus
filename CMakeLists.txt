cmake_minimum_required(VERSION 3.24)

project(Qumulus LANGUAGES CXX)

include(FetchContent)
include(CTest)
find_package(Java 11 REQUIRED COMPONENTS Runtime)

set(ANTLR_VERSION 4.13.2)
set(ANTLR_JAR "${CMAKE_BINARY_DIR}/tools/antlr-${ANTLR_VERSION}-complete.jar")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
if(NOT EXISTS "${ANTLR_JAR}")
    file(DOWNLOAD
        "https://www.antlr.org/download/antlr-${ANTLR_VERSION}-complete.jar"
        "${ANTLR_JAR}"
        EXPECTED_HASH SHA256=EAE2DFA119A64327444672AFF63E9EC35A20180DC5B8090B7A6AB85125DF4D76
        TLS_VERIFY ON
        STATUS ANTLR_DOWNLOAD_STATUS
    )
    list(GET ANTLR_DOWNLOAD_STATUS 0 ANTLR_DOWNLOAD_CODE)
    if(NOT ANTLR_DOWNLOAD_CODE EQUAL 0)
        list(GET ANTLR_DOWNLOAD_STATUS 1 ANTLR_DOWNLOAD_MESSAGE)
        message(FATAL_ERROR "Failed to download the pinned ANTLR tool: ${ANTLR_DOWNLOAD_MESSAGE}")
    endif()
endif()

set(ANTLR4_INSTALL OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_CPP_TESTS OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(WITH_DEMO OFF CACHE BOOL "" FORCE)
set(WITH_STATIC_CRT OFF CACHE BOOL "" FORCE)
FetchContent_Declare(antlr4_source
    URL https://github.com/antlr/antlr4/archive/refs/tags/4.13.2.tar.gz
    URL_HASH SHA256=9F18272A9B32B622835A3365F850DD1063D60F5045FB1E12CE475AE6E18A35BB
    SOURCE_SUBDIR runtime/Cpp
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(antlr4_source)

set(ANTLR_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(ANTLR_LEXER_GRAMMAR "${CMAKE_CURRENT_SOURCE_DIR}/language/grammar/QumulusLexer.g4")
set(ANTLR_PARSER_GRAMMAR "${CMAKE_CURRENT_SOURCE_DIR}/language/grammar/QumulusParser.g4")
set(ANTLR_GENERATED_SOURCES
    "${ANTLR_GENERATED_DIR}/QumulusLexer.cpp"
    "${ANTLR_GENERATED_DIR}/QumulusParser.cpp"
    "${ANTLR_GENERATED_DIR}/QumulusParserBaseVisitor.cpp"
    "${ANTLR_GENERATED_DIR}/QumulusParserVisitor.cpp"
)
set(ANTLR_GENERATED_HEADERS
    "${ANTLR_GENERATED_DIR}/QumulusLexer.h"
    "${ANTLR_GENERATED_DIR}/QumulusParser.h"
    "${ANTLR_GENERATED_DIR}/QumulusParserBaseVisitor.h"
    "${ANTLR_GENERATED_DIR}/QumulusParserVisitor.h"
)

add_custom_command(
    OUTPUT ${ANTLR_GENERATED_SOURCES} ${ANTLR_GENERATED_HEADERS}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${ANTLR_GENERATED_DIR}"
    COMMAND "${Java_JAVA_EXECUTABLE}" -jar "${ANTLR_JAR}"
        -Dlanguage=Cpp -no-listener -visitor
        -o "${ANTLR_GENERATED_DIR}" "${ANTLR_LEXER_GRAMMAR}"
    COMMAND "${Java_JAVA_EXECUTABLE}" -jar "${ANTLR_JAR}"
        -Dlanguage=Cpp -no-listener -visitor
        -lib "${ANTLR_GENERATED_DIR}"
        -o "${ANTLR_GENERATED_DIR}" "${ANTLR_PARSER_GRAMMAR}"
    DEPENDS "${ANTLR_LEXER_GRAMMAR}" "${ANTLR_PARSER_GRAMMAR}" "${ANTLR_JAR}"
    VERBATIM
    COMMENT "Generating the Qumulus C++ lexer and parser with ANTLR"
)

add_library(qumulus_frontend
    language/src/Frontend.cpp
    ${ANTLR_GENERATED_SOURCES}
    ${ANTLR_GENERATED_HEADERS}
)
target_compile_features(qumulus_frontend PUBLIC cxx_std_17)
target_include_directories(qumulus_frontend
    PUBLIC language/include
    PRIVATE "${ANTLR_GENERATED_DIR}"
)
target_link_libraries(qumulus_frontend PUBLIC antlr4_static)

add_library(qumulus_language
    language/src/LanguageVersion.cpp
    language/src/Binder.cpp
)
target_compile_features(qumulus_language PUBLIC cxx_std_17)
target_include_directories(qumulus_language PUBLIC language/include)
target_link_libraries(qumulus_language PUBLIC qumulus_frontend)
add_library(Qumulus::Language ALIAS qumulus_language)

add_library(qumulus_compiler_adapter
    compiler/adapter/CompilerAdapter.cpp
)
target_compile_features(qumulus_compiler_adapter PUBLIC cxx_std_17)
target_include_directories(qumulus_compiler_adapter
    PUBLIC
        language/include
        compiler/adapter
)
target_link_libraries(qumulus_compiler_adapter PUBLIC qumulus_language)
add_library(Qumulus::CompilerAdapter ALIAS qumulus_compiler_adapter)

set(QUMULUS_PRIVATE_BACKEND_SOURCE "" CACHE FILEPATH
    "Private native backend implementation source")
if(QUMULUS_PRIVATE_BACKEND_SOURCE)
    if(NOT EXISTS "${QUMULUS_PRIVATE_BACKEND_SOURCE}")
        message(FATAL_ERROR
            "QUMULUS_PRIVATE_BACKEND_SOURCE does not exist: "
            "${QUMULUS_PRIVATE_BACKEND_SOURCE}")
    endif()

    add_executable(qumulus_cli
        cli/main.cpp
        compiler/adapter/NativeBackend.hpp
        "${QUMULUS_PRIVATE_BACKEND_SOURCE}"
    )
    target_compile_features(qumulus_cli PRIVATE cxx_std_17)
    target_include_directories(qumulus_cli PRIVATE
        language/include
        compiler/adapter
    )
    target_link_libraries(qumulus_cli PRIVATE qumulus_compiler_adapter)
    set_target_properties(qumulus_cli PROPERTIES
        OUTPUT_NAME "Qumulus.CLI"
    )
endif()

if(BUILD_TESTING)
    add_executable(qumulus_frontend_tests tests/frontend_tests.cpp)
    target_compile_features(qumulus_frontend_tests PRIVATE cxx_std_17)
    target_compile_definitions(qumulus_frontend_tests
        PRIVATE QUMULUS_REPOSITORY_ROOT="${CMAKE_SOURCE_DIR}"
    )
    target_link_libraries(qumulus_frontend_tests PRIVATE qumulus_frontend)
    add_test(NAME qumulus_frontend_tests COMMAND qumulus_frontend_tests)

    add_executable(qumulus_binder_tests tests/binder_tests.cpp)
    target_compile_features(qumulus_binder_tests PRIVATE cxx_std_17)
    target_compile_definitions(qumulus_binder_tests
        PRIVATE QUMULUS_REPOSITORY_ROOT="${CMAKE_SOURCE_DIR}"
    )
    target_link_libraries(qumulus_binder_tests
        PRIVATE qumulus_compiler_adapter
    )
    add_test(NAME qumulus_binder_tests COMMAND qumulus_binder_tests)
endif()
