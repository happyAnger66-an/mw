cmake_minimum_required(VERSION 3.8)
project(mw_shm)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem)
find_package(glog REQUIRED)

add_compile_options(-g -O0)
# uncomment the following section in order to fill in
# further dependencies manually.
# find_package(<dependency> REQUIRED)
set(${PROJECT_NAME}_SRCS
  src/shm_stats/shm_hz.cpp
  src/shm_stats/shm_latency.cpp
  src/shm_stats/shm_latency_mgr.cpp
  src/shm_stats/shm_cnts.cpp
  src/shm_stats/shm_cnts_mgr.cpp
  src/shm_stats/shm_names.cpp
  src/shm_probe/shm_probe.cpp
  src/shm_item.cpp
  src/shm_segment.cpp
  src/shm_util.cpp
  src/time_util.cpp
)

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_SRCS})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

target_link_libraries(${PROJECT_NAME} PUBLIC
  Boost::filesystem
  glog::glog
)

target_include_directories(${PROJECT_NAME} PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")

# specific order: dependents before dependencies

install(
  TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

# Export old-style CMake variables
ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME})
ament_export_libraries(Boost::filesystem)
ament_export_libraries(glog::glog)

# Export modern CMake targets
ament_export_targets(${PROJECT_NAME})
#ament_export_dependencies(Boost::filesystem)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()

install(
  DIRECTORY include/
  DESTINATION include
)

