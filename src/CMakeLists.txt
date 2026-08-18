configure_file("cmaked.h.in" "include/cmaked.h" @ONLY)

add_library(cmaked_lib
  STATIC
  builtin_commands.cpp
  cmake_document.cpp
  config.cpp
  json_rpc_connection.cpp
  lsp_server.cpp
)
set_target_properties(cmaked_lib
  PROPERTIES
  OUTPUT_NAME "cmaked"
)
target_include_directories(cmaked_lib
  PUBLIC
  ${CMAKE_CURRENT_LIST_DIR}
  "${CMAKE_CURRENT_BINARY_DIR}/include"
)
target_link_libraries(cmaked_lib
  PUBLIC
  absl::flat_hash_map
  absl::status
  absl::statusor
  absl::strings
  absl::absl_check
  absl::absl_log
  nlohmann_json::nlohmann_json
)

add_executable(cmaked main.cpp)
target_link_libraries(cmaked PRIVATE cmaked_lib)
