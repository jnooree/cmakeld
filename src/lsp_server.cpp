#include "lsp_server.h"

#include <filesystem>
#include <optional>
#include <string>
#include <utility>

#include <absl/status/status.h>
#include <absl/strings/str_cat.h>
#include <nlohmann/json.hpp>

namespace cmaked {
namespace {

nlohmann::json to_json(const Position &position) {
  return {
    {      "line",      position.line },
    { "character", position.character }
  };
}

nlohmann::json to_json(const Range &range) {
  return {
    { "start", to_json(range.start) },
    {   "end",   to_json(range.end) }
  };
}

nlohmann::json to_json(const Diagnostic &diagnostic) {
  return {
    {    "range", to_json(diagnostic.range) },
    { "severity",       diagnostic.severity },
    {   "source",   "cmake-language-server" },
    {  "message",        diagnostic.message }
  };
}

nlohmann::json to_json(const DocumentSymbol &symbol) {
  return {
    {           "name",                     symbol.name },
    {           "kind",                     symbol.kind },
    {          "range",           to_json(symbol.range) },
    { "selectionRange", to_json(symbol.selection_range) }
  };
}

nlohmann::json to_json(const CompletionItem &item) {
  return {
    { "label", item.label },
    { "kind", item.kind },
    { "detail", item.detail },
    { "documentation", { "kind", "markdown" }, { "value", item.documentation } }
  };
}

Position parse_position(const nlohmann::json &payload) {
  return Position { payload.value("line", 0), payload.value("character", 0) };
}

Range parse_range(const nlohmann::json &payload) {
  return Range { parse_position(payload.at("start")),
                 parse_position(payload.at("end")) };
}

TextChange parse_text_change(const nlohmann::json &payload) {
  TextChange change;
  change.text = payload.value("text", "");
  if (payload.contains("range")) {
    change.has_range = true;
    change.range = parse_range(payload.at("range"));
  }
  return change;
}

}  // namespace

LspServer::LspServer(std::istream &input, std::ostream &output,
                     ServerConfig config)
    : connection_(input, output), config_(std::move(config)) { }

absl::Status LspServer::run() {
  while (!exit_requested_) {
    absl::StatusOr<std::optional<nlohmann::json>> message =
        connection_.read_message();
    if (!message.ok()) {
      return message.status();
    }
    if (!message->has_value()) {
      break;
    }
    absl::Status status = handle_message(**message);
    if (!status.ok()) {
      return status;
    }
  }
  return absl::OkStatus();
}

absl::Status LspServer::handle_message(const nlohmann::json &message) {
  const std::string method = message.value("method", "");
  if (method == "initialize") {
    return handle_initialize(message);
  }
  if (method == "initialized") {
    return absl::OkStatus();
  }
  if (method == "shutdown") {
    return handle_shutdown(message);
  }
  if (method == "exit") {
    exit_requested_ = true;
    return absl::OkStatus();
  }
  if (method == "textDocument/didOpen") {
    return handle_did_open(message);
  }
  if (method == "textDocument/didChange") {
    return handle_did_change(message);
  }
  if (method == "textDocument/didClose") {
    return handle_did_close(message);
  }
  if (method == "textDocument/hover") {
    return handle_hover(message);
  }
  if (method == "textDocument/completion") {
    return handle_completion(message);
  }
  if (method == "textDocument/documentSymbol") {
    return handle_document_symbol(message);
  }
  if (message.contains("id")) {
    return send_error(message.at("id"), -32601,
                      absl::StrCat("method not found: ", method));
  }
  return absl::OkStatus();
}

absl::Status LspServer::handle_initialize(const nlohmann::json &message) {
  nlohmann::json capabilities = {
    {       "textDocumentSync",
     { { "openClose", true },
     { "change", 2 },
     { "save", { "includeText", false } } }                     },
    {          "hoverProvider",             config_.enable_hover },
    {     "completionProvider", { { "resolveProvider", false } } },
    { "documentSymbolProvider",                             true },
  };
  return send_response(message.at("id"),
                       {
                           { "capabilities",capabilities                                       },
                           {   "serverInfo",
                            { { "name", "cmake-language-server" },
                            { "version", "0.1.0" } } }
  });
}

absl::Status LspServer::handle_shutdown(const nlohmann::json &message) {
  shutdown_requested_ = true;
  return send_response(message.at("id"), nullptr);
}

absl::Status LspServer::handle_did_open(const nlohmann::json &message) {
  const nlohmann::json &document = message.at("params").at("textDocument");
  const std::string uri = document.at("uri").get<std::string>();

  CMakeDocument cmake_document(uri);
  cmake_document.set_text(document.value("text", ""));
  documents_.insert_or_assign(uri, std::move(cmake_document));
  return publish_diagnostics(uri);
}

absl::Status LspServer::handle_did_change(const nlohmann::json &message) {
  const std::string uri =
      message.at("params").at("textDocument").at("uri").get<std::string>();
  auto it = documents_.find(uri);
  if (it == documents_.end()) {
    return absl::NotFoundError("document not open");
  }

  CMakeDocument &document = it->second;
  for (const nlohmann::json &change_json:
       message.at("params").at("contentChanges")) {
    absl::StatusOr<std::string> updated =
        document.apply_change(parse_text_change(change_json));
    if (!updated.ok()) {
      return updated.status();
    }
    document.update_text(*std::move(updated));
  }
  return publish_diagnostics(uri);
}

absl::Status LspServer::handle_did_close(const nlohmann::json &message) {
  const std::string uri =
      message.at("params").at("textDocument").at("uri").get<std::string>();
  documents_.erase(uri);
  return connection_.write_message({
      { "jsonrpc",                            "2.0"                  },
      {  "method",                  "textDocument/publishDiagnostics" },
      {  "params",
       { { "uri", uri }, { "diagnostics", nlohmann::json::array() } } },
  });
}

absl::Status LspServer::handle_hover(const nlohmann::json &message) {
  const nlohmann::json &params = message.at("params");
  const std::string uri =
      params.at("textDocument").at("uri").get<std::string>();
  const auto it = documents_.find(uri);
  if (it == documents_.end()) {
    return send_response(message.at("id"), nullptr);
  }
  const std::optional<HoverResult> hover =
      it->second.hover(parse_position(params.at("position")));
  if (!hover.has_value()) {
    return send_response(message.at("id"), nullptr);
  }
  return send_response(
      message.at("id"),
      {
          { "contents",
           { { "kind", "markdown" }, { "value", hover->markdown } } },
          {    "range",                       to_json(hover->range) }
  });
}

absl::Status LspServer::handle_completion(const nlohmann::json &message) {
  const std::string uri =
      message.at("params").at("textDocument").at("uri").get<std::string>();
  const auto it = documents_.find(uri);
  if (it == documents_.end()) {
    return send_response(message.at("id"), nlohmann::json::array());
  }

  nlohmann::json items = nlohmann::json::array();
  if (config_.enable_completion) {
    for (const CompletionItem &item: it->second.completions()) {
      items.push_back(to_json(item));
    }
  }
  return send_response(message.at("id"), items);
}

absl::Status LspServer::handle_document_symbol(const nlohmann::json &message) {
  const std::string uri =
      message.at("params").at("textDocument").at("uri").get<std::string>();
  const auto it = documents_.find(uri);
  if (it == documents_.end()) {
    return send_response(message.at("id"), nlohmann::json::array());
  }

  nlohmann::json symbols = nlohmann::json::array();
  for (const DocumentSymbol &symbol: it->second.analyze().symbols) {
    symbols.push_back(to_json(symbol));
  }
  return send_response(message.at("id"), symbols);
}

absl::Status LspServer::publish_diagnostics(const std::string &uri) {
  const auto it = documents_.find(uri);
  if (it == documents_.end()) {
    return absl::NotFoundError("document not open");
  }

  nlohmann::json diagnostics = nlohmann::json::array();
  if (config_.enable_diagnostics) {
    for (const Diagnostic &diagnostic: it->second.analyze().diagnostics) {
      diagnostics.push_back(to_json(diagnostic));
    }
  }
  return connection_.write_message({
      { "jsonrpc",                                              "2.0" },
      {  "method",                  "textDocument/publishDiagnostics" },
      {  "params", { { "uri", uri }, { "diagnostics", diagnostics } } },
  });
}

absl::Status LspServer::send_response(const nlohmann::json &id,
                                      nlohmann::json result) {
  return connection_.write_message({
      { "jsonrpc",             "2.0" },
      {      "id",                id },
      {  "result", std::move(result) }
  });
}

absl::Status LspServer::send_error(const nlohmann::json &id, int code,
                                   const std::string &message) {
  return connection_.write_message({
      { "jsonrpc",                                        "2.0" },
      {      "id",                                           id },
      {   "error", { { "code", code }, { "message", message } } },
  });
}

ServerConfig load_server_config(const std::filesystem::path &workspace_root) {
  const std::filesystem::path config_path =
      workspace_root / ".cmake-language-server.jsonc";
  const absl::StatusOr<ServerConfig> loaded = load_config(config_path);
  if (!loaded.ok()) {
    return ServerConfig {};
  }
  return *loaded;
}

}  // namespace cmaked
