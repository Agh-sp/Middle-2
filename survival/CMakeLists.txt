if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
	cmake_minimum_required(VERSION 3.10)
	project(Middle2SurvivalBootstrap LANGUAGES CXX)
	enable_testing()
endif()

add_executable(Middle2SurvivalBootstrap main.cpp)
target_compile_features(Middle2SurvivalBootstrap PRIVATE cxx_std_17)

add_test(
	NAME Middle2SurvivalBootstrapOnce
	COMMAND Middle2SurvivalBootstrap --once
)
