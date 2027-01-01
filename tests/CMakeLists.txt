cmake_minimum_required(VERSION 3.22)
project(scene-anchor-tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
add_executable(
  test_tree_store
  test_tree_store.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/tree_store.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/projection.cpp
)
target_link_libraries(test_tree_store PRIVATE Qt6::Core)

enable_testing()
add_test(NAME tree_store COMMAND test_tree_store)

add_executable(test_remove_confirmation test_remove_confirmation.cpp)
target_link_libraries(test_remove_confirmation PRIVATE Qt6::Widgets)
add_test(NAME remove_confirmation COMMAND test_remove_confirmation -platform minimal)

add_executable(test_scene_rows test_scene_rows.cpp)
target_link_libraries(test_scene_rows PRIVATE Qt6::Widgets)
add_test(NAME scene_rows COMMAND test_scene_rows -platform minimal)

add_executable(test_scene_follow test_scene_follow.cpp)
target_link_libraries(test_scene_follow PRIVATE Qt6::Widgets)
add_test(NAME scene_follow COMMAND test_scene_follow -platform minimal)

add_executable(test_scene_graph test_scene_graph.cpp)
target_link_libraries(test_scene_graph PRIVATE Qt6::Core)
add_test(NAME scene_graph COMMAND test_scene_graph)
