cmake_minimum_required(VERSION 3.16)
project(AegisVibe C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)

include_directories(
    include
    tests
)

# Common Core Sources
set(AEGIS_CORE_SRCS
    src/dsp/aegis_fft.c
    src/dsp/aegis_features.c
    src/tinyml/iso_10816.c
    src/tinyml/anomaly_detector.c
    src/hal/hal_accel_mock.c
    src/app/app_state.c
    src/app/cli.c
)

# Host Simulation Executable
add_executable(aegis_simulator
    src/main.cpp
    ${AEGIS_CORE_SRCS}
)
target_link_libraries(aegis_simulator m)

# Unit Tests
enable_testing()

add_executable(test_fft tests/test_fft.c src/dsp/aegis_fft.c)
target_link_libraries(test_fft m)
add_test(NAME TestFFT COMMAND test_fft)

add_executable(test_features tests/test_features.c src/dsp/aegis_features.c src/dsp/aegis_fft.c)
target_link_libraries(test_features m)
add_test(NAME TestFeatures COMMAND test_features)

add_executable(test_anomaly tests/test_anomaly.c src/tinyml/iso_10816.c src/tinyml/anomaly_detector.c)
target_link_libraries(test_anomaly m)
add_test(NAME TestAnomaly COMMAND test_anomaly)
