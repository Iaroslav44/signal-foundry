cmake_minimum_required(VERSION 3.16)
project(SignalFoundryOptics LANGUAGES CXX)

set(model_dir "${CMAKE_CURRENT_LIST_DIR}/../Source/SignalFoundry")
add_executable(optics_lab
    "${model_dir}/Private/OpticsModel.cpp"
    main.cpp
    Checks.cpp
    Benchmark.cpp
    Replay.cpp
)
target_include_directories(optics_lab PRIVATE "${model_dir}/Public")
target_compile_features(optics_lab PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(optics_lab PRIVATE /W4 /WX)
else()
    target_compile_options(optics_lab PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
add_test(NAME optics.all_chambers COMMAND optics_lab --test)
foreach(chamber RANGE 1 3)
    add_test(NAME optics.replay.${chamber} COMMAND optics_lab --replay ${chamber})
endforeach()
add_test(NAME optics.invalid_chamber COMMAND optics_lab --replay 4)
set_tests_properties(optics.invalid_chamber PROPERTIES WILL_FAIL TRUE)
