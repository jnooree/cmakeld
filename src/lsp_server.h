#ifndef CMAKED_LSP_SERVER_H_
#define CMAKED_LSP_SERVER_H_

#include <filesystem>
#include <istream>
#include <ostream>
#include <string>

#include <absl/container/flat_hash_map.h>
#include <absl/status/status.h>

#include "config.h"
#include "cmake_document.h"
#include "json_rpc_connection.h"

namespace cmaked {

class LspServer {
public:
  LspServer(std::istream &input, std::ostream &output, ServerConfig config);

  absl::Status run();

private:
  absl::Status handle_message(const nlohmann::json &message);
  absl::Status handle_initialize(const nlohmann::json &message);
  absl::Status handle_shutdown(const nlohmann::json &message);
  absl::Status handle_did_open(const nlohmann::json &message);
  absl::Status handle_did_change(const nlohmann::json &message);
  absl::Status handle_did_close(const nlohmann::json &message);
  absl::Status handle_hover(const nlohmann::json &message);
  absl::Status handle_completion(const nlohmann::json &message);
  absl::Status handle_document_symbol(const nlohmann::json &message);
  absl::Status publish_diagnostics(const std::string &uri);
  absl::Status send_response(const nlohmann::json &id, nlohmann::json result);
  absl::Status send_error(const nlohmann::json &id, int code,
                          const std::string &message);

  JsonRpcConnection connection_;
  ServerConfig config_;
  absl::flat_hash_map<std::string, CMakeDocument> documents_;
  bool shutdown_requested_ = false;
  bool exit_requested_ = false;
};

ServerConfig load_server_config(const std::filesystem::path &workspace_root);

}  // namespace cmaked

#endif /* CMAKED_LSP_SERVER_H_ */
