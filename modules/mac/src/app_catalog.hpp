#pragma once

#include <optional>
#include <string>
#include <vector>

namespace jarvis::mac {

struct App {
    std::string label;                 // como aparece para a pessoa
    std::string bundle_id;             // identificador único do app no macOS
    std::vector<std::string> aliases;  // outros jeitos de chamar, em minúsculas
};

// Os únicos aplicativos que o Jarvis pode abrir. Para permitir outro, acrescente uma linha
// em app_catalog.cpp (o bundle_id sai de: osascript -e 'id of app "Nome"').
const std::vector<App>& app_catalog();

std::optional<App> find_app(const std::string& name);

}  // namespace jarvis::mac
