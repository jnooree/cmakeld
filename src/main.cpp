#include <filesystem>
#include <iostream>

#include "lsp_server.h"

int main() {
  const cmaked::ServerConfig config =
      cmaked::load_server_config(std::filesystem::current_path());
  cmaked::LspServer server(std::cin, std::cout, config);
  const absl::Status status = server.run();
  if (!status.ok()) {
    std::cerr << status.ToString() << '\n';
    return 1;
  }
  return 0;
}
