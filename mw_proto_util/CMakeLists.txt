cmake_minimum_required(VERSION 3.8)
project(mw_proto_util)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(Protobuf REQUIRED)
find_package(glog REQUIRED)
find_package(mw_base REQUIRED)
find_package(Boost REQUIRED COMPONENTS filesystem)

set(${PROJECT_NAME}_SRCS
  src/proto_compare.cpp
  src/proto_io.cpp
)

add_library(${PROJECT_NAME} SHARED ${${PROJECT_NAME}_SRCS})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_17)

target_link_libraries(${PROJECT_NAME}
  glog::glog
  ${Boost_FILESYSTEM_LIBRARY}
  ${Protobuf_LIBRARIES}
)

target_include_directories(${PROJECT_NAME} PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")
#
# specific order: dependents before dependencies
ament_target_dependencies(${PROJECT_NAME}
  mw_base
)

install(
  TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

#ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME} ${Boost_FILESYSTEM_LIBRARY})

# Export modern CMake targets
ament_export_targets(${PROJECT_NAME})
ament_export_dependencies(glog)
ament_export_dependencies(Protobuf)
ament_export_dependencies(mw_base)
ament_export_dependencies(Boost)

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

#install(
#  TARGETS ${PROJECT_NAME} EXPORT ${PROJECT_NAME}
#  ARCHIVE DESTINATION lib
#  LIBRARY DESTINATION lib
#  RUNTIME DESTINATION bin
#)

ament_package()

install(
  DIRECTORY include/
  DESTINATION include
)
