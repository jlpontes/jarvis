// jarvis-mac: cliente para máquinas. Lê UM Command em JSON na entrada padrão e escreve a
// Response em JSON na saída padrão. É assim que o jarvis-app (Python) usa as mãos em C++.
//
//   echo '{"module": "mac", "action": "bateria", "args": {}}' | jarvis-mac
//
// JARVIS_NOTIFIER_APP: caminho do mini-app de avisos, que o jarvis-app instala.
// Não abre banco nenhum: os dados moram no jarvis-app.

#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "jarvis/command.hpp"
#include "jarvis/mac/mac_module.hpp"
#include "jarvis/registry.hpp"

namespace {

int answer(const jarvis::Response& response) {
    const nlohmann::json body = {
        {"ok", response.ok}, {"message", response.message}, {"data", response.data}};
    // replace: um byte inválido vira '?' em vez de derrubar o programa.
    std::cout << body.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) << "\n";
    return response.ok ? 0 : 1;
}

}  // namespace

int main() {
    try {
        const nlohmann::json input = nlohmann::json::parse(std::cin);

        jarvis::Command cmd;
        cmd.module = input.at("module").get<std::string>();
        cmd.action = input.at("action").get<std::string>();
        cmd.args = input.value("args", nlohmann::json::object());

        jarvis::ModuleRegistry registry;
        const char* notifier = std::getenv("JARVIS_NOTIFIER_APP");
        registry.add(std::make_unique<jarvis::mac::MacModule>(
            jarvis::mac::run_program, notifier != nullptr ? std::string(notifier) : ""));
        return answer(registry.dispatch(cmd));
    } catch (const nlohmann::json::exception&) {
        return answer(jarvis::Response::error("Entrada inválida: esperava um Command em JSON."));
    } catch (const std::exception& e) {
        std::cerr << "Erro fatal: " << e.what() << "\n";
        return 2;
    }
}
