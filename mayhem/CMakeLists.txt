# Fuzz build: Fields2Cover (+ its FetchContent deps) as a subproject, compiled with the sanitizer
# flags from mayhem/build.sh, and one libFuzzer + one standalone binary per harness.
cmake_minimum_required(VERSION 3.12.4...3.22)
project(Fields2CoverFuzz C CXX)
add_subdirectory(.. fields2cover)

set(F2C_HARNESSES fuzz_parser_gml fuzz_parser_json fuzz_parser_swaths fuzz_path_load
    fuzz_wkt_pipeline fuzz_wkt_decomp)
add_library(f2c_standalone_main OBJECT ${STANDALONE_FUZZ_MAIN})
set_source_files_properties(${STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
foreach(h ${F2C_HARNESSES})
  add_executable(${h} harnesses/${h}.cpp ${LSAN_OFF_SRC})
  target_link_libraries(${h} PRIVATE Fields2Cover)
  target_link_options(${h} PRIVATE ${LIB_FUZZING_ENGINE})
  add_executable(${h}-standalone harnesses/${h}.cpp ${LSAN_OFF_SRC} $<TARGET_OBJECTS:f2c_standalone_main>)
  target_link_libraries(${h}-standalone PRIVATE Fields2Cover)
endforeach()
