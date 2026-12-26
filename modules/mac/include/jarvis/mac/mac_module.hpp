#pragma once

#include <string>
#include <vector>

#include "jarvis/command.hpp"
#include "jarvis/mac/process.hpp"
#include "jarvis/module.hpp"

namespace jarvis::mac {

// Módulo "mac": as mãos do Jarvis no computador. Só faz o que está nesta lista fixa de ações,
// e só abre os aplicativos permitidos em app_catalog.cpp.
class MacModule final : public jarvis::IModule {
public:
    // notifier_app: caminho do mini-app que mostra os avisos. Vazio = avisos desligados.
    explicit MacModule(Runner runner = run_program, std::string notifier_app = "");

    std::string name() const override;
    std::vector<jarvis::ActionInfo> actions() const override;
    jarvis::Response handle(const jarvis::Command& cmd) override;

private:
    jarvis::Response open_app(const jarvis::Command& cmd) const;
    jarvis::Response list_apps() const;
    jarvis::Response volume(const jarvis::Command& cmd) const;
    jarvis::Response battery() const;
    jarvis::Response notify(const jarvis::Command& cmd) const;

    Runner run_;
    std::string notifier_app_;
};

}  // namespace jarvis::mac
