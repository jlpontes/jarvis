#include "jarvis/mac/mac_module.hpp"

#include <regex>
#include <utility>

#include "app_catalog.hpp"

namespace jarvis::mac {

namespace {

// Lê o volume como "75,false". Converter cada campo para texto evita que o AppleScript
// devolva uma lista. Ideia do projeto cyanheads/macos-mcp-server (Apache 2.0).
constexpr const char* kReadVolume =
    "set vs to get volume settings\n"
    "return (output volume of vs as text) & \",\" & (output muted of vs as text)";

std::string allowed_apps() {
    std::string text;
    for (const App& app : app_catalog()) {
        text += (text.empty() ? "" : ", ") + app.label;
    }
    return text;
}

}  // namespace

MacModule::MacModule(Runner runner) : run_(std::move(runner)) {}

std::string MacModule::name() const {
    return "mac";
}

std::vector<jarvis::ActionInfo> MacModule::actions() const {
    return {
        {"abrir", "Abre um aplicativo permitido: {\"app\": \"Safari\"}"},
        {"apps", "Lista os aplicativos que podem ser abertos"},
        {"volume", "Mostra ou muda o volume: {\"level\": 0-100, \"muted\": true|false}"},
        {"bateria", "Mostra a carga da bateria"},
    };
}

jarvis::Response MacModule::handle(const jarvis::Command& cmd) {
    if (cmd.action == "abrir") {
        return open_app(cmd);
    }
    if (cmd.action == "apps") {
        return list_apps();
    }
    if (cmd.action == "volume") {
        return volume(cmd);
    }
    if (cmd.action == "bateria") {
        return battery();
    }
    return jarvis::Response::error("Ação desconhecida: " + cmd.action);
}

jarvis::Response MacModule::open_app(const jarvis::Command& cmd) const {
    if (!cmd.args.contains("app") || !cmd.args["app"].is_string()) {
        return jarvis::Response::error("Diga qual aplicativo abrir.");
    }

    const std::string wanted = cmd.args["app"].get<std::string>();
    const std::optional<App> app = find_app(wanted);
    if (!app) {
        return jarvis::Response::error("Não tenho permissão para abrir '" + wanted +
                                       "'. Posso abrir: " + allowed_apps() + ".");
    }

    const RunResult result = run_({"/usr/bin/open", "-b", app->bundle_id});
    if (result.exit_code != 0) {
        return jarvis::Response::error("Não consegui abrir " + app->label +
                                       ". Ele está instalado neste Mac?");
    }
    return jarvis::Response::success("Abri: " + app->label + ".", {{"app", app->label}});
}

jarvis::Response MacModule::list_apps() const {
    nlohmann::json labels = nlohmann::json::array();
    for (const App& app : app_catalog()) {
        labels.push_back(app.label);
    }
    return jarvis::Response::success("Posso abrir: " + allowed_apps() + ".", std::move(labels));
}

jarvis::Response MacModule::volume(const jarvis::Command& cmd) const {
    std::string changes;

    if (cmd.args.contains("level") && !cmd.args["level"].is_null()) {
        const nlohmann::json& level = cmd.args["level"];
        // Confere o tipo e a faixa antes de montar o AppleScript: só entram números de 0 a 100.
        if (!level.is_number_integer() || level < 0 || level > 100) {
            return jarvis::Response::error("O volume vai de 0 a 100.");
        }
        changes += " output volume " + std::to_string(level.get<int>());
    }
    if (cmd.args.contains("muted") && !cmd.args["muted"].is_null()) {
        const nlohmann::json& muted = cmd.args["muted"];
        if (!muted.is_boolean()) {
            return jarvis::Response::error("Use true ou false para silenciar.");
        }
        changes += muted.get<bool>() ? " output muted true" : " output muted false";
    }

    if (!changes.empty()) {
        const RunResult changed = run_({"/usr/bin/osascript", "-e", "set volume" + changes});
        if (changed.exit_code != 0) {
            return jarvis::Response::error("Não consegui mudar o volume.");
        }
    }

    // Sempre lê de volta: a resposta diz como o volume FICOU, não como foi pedido.
    const RunResult read = run_({"/usr/bin/osascript", "-e", kReadVolume});
    std::smatch match;
    if (read.exit_code != 0 ||
        !std::regex_search(read.output, match, std::regex(R"(^(\d+),(true|false))"))) {
        return jarvis::Response::error(
            "Não consegui ler o volume. A saída de som atual talvez não permita controlar.");
    }

    const int level = std::stoi(match[1].str());
    const bool muted = match[2].str() == "true";
    const std::string text =
        "Volume em " + std::to_string(level) + "%" + (muted ? ", no mudo." : ".");
    return jarvis::Response::success(text, {{"level", level}, {"muted", muted}});
}

jarvis::Response MacModule::battery() const {
    const RunResult read = run_({"/usr/bin/pmset", "-g", "batt"});
    std::smatch match;
    if (read.exit_code != 0 ||
        !std::regex_search(read.output, match, std::regex(R"((\d+)%; ([^;]+);)"))) {
        return jarvis::Response::error("Não encontrei uma bateria neste Mac.");
    }

    const int percent = std::stoi(match[1].str());
    const std::string state = match[2].str();
    // "AC attached; not charging" e "charged" também estão na tomada, mas sem carregar.
    const bool charging = state == "charging" || state == "finishing charge";
    const bool plugged = state != "discharging";

    const std::string where = charging ? "carregando" : plugged ? "na tomada" : "fora da tomada";
    return jarvis::Response::success(
        "Bateria em " + std::to_string(percent) + "%, " + where + ".",
        {{"percent", percent}, {"charging", charging}, {"plugged_in", plugged}});
}

}  // namespace jarvis::mac
