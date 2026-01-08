cmake_minimum_required(VERSION 3.8)
project(mw_common)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(glog REQUIRED)
find_package(absl REQUIRED)
find_package(mw_base REQUIRED)
find_package(mw_common_protos REQUIRED)
find_package(mw_proto_util REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem)

set(${PROJECT_NAME}_SRCS
  src/robot_info.cc
)

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_SRCS})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

target_include_directories(${PROJECT_NAME} PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")

target_link_libraries(${PROJECT_NAME}
  glog::glog
  absl::strings
)
#ament_export_include_directories(include)
#ament_export_libraries(${PROJECT_NAME})

# Export modern CMake targets
# specific order: dependents before dependencies
ament_target_dependencies(${PROJECT_NAME}
  mw_base
  mw_common_protos
  mw_proto_util)

ament_export_targets(${PROJECT_NAME})
ament_export_dependencies(absl)
ament_export_dependencies(glog)
ament_export_dependencies(mw_base)
ament_export_dependencies(mw_common_protos)
ament_export_dependencies(mw_proto_util)

# uncomment the following section in order to fill in
# further dependencies manually.
# find_package(<dependency> REQUIRED)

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

install(
  TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

ament_package()

install(
  DIRECTORY include/
  DESTINATION include
)