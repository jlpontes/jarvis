#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "jarvis/mac/mac_module.hpp"

namespace {

using Calls = std::vector<std::vector<std::string>>;

jarvis::Command make_cmd(std::string action, nlohmann::json args = nlohmann::json::object()) {
    return {"mac", std::move(action), std::move(args)};
}

// Módulo com um executor falso: anota as chamadas e devolve sempre a mesma saída.
jarvis::mac::MacModule fake_mac(Calls& calls, std::string output, int exit_code = 0) {
    return jarvis::mac::MacModule([&calls, output, exit_code](const std::vector<std::string>& a) {
        calls.push_back(a);
        return jarvis::mac::RunResult{exit_code, output};
    });
}

}  // namespace

TEST_CASE("abrir usa o identificador do app, sem shell", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "");

    REQUIRE(mac.handle(make_cmd("abrir", {{"app", "chrome"}})).ok);
    REQUIRE(calls == Calls{{"/usr/bin/open", "-b", "com.google.Chrome"}});
}

TEST_CASE("abrir recusa app fora da lista sem executar nada", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "");

    for (const char* name : {"Terminal", "", "Safari; rm -rf /", "../../bin/sh", "-a Terminal"}) {
        INFO("app: " << name);
        REQUIRE_FALSE(mac.handle(make_cmd("abrir", {{"app", name}})).ok);
    }
    REQUIRE_FALSE(mac.handle(make_cmd("abrir")).ok);
    REQUIRE_FALSE(mac.handle(make_cmd("abrir", {{"app", 3}})).ok);
    REQUIRE(calls.empty());
}

TEST_CASE("abrir avisa quando o app não está instalado", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "", 1);

    REQUIRE_FALSE(mac.handle(make_cmd("abrir", {{"app", "Spotify"}})).ok);
}

TEST_CASE("volume sem argumentos só lê", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "75,false\n");

    const jarvis::Response resp = mac.handle(make_cmd("volume"));

    REQUIRE(resp.ok);
    REQUIRE(resp.data == nlohmann::json{{"level", 75}, {"muted", false}});
    REQUIRE(calls.size() == 1);
}

TEST_CASE("volume muda e lê de volta", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "30,true\n");

    REQUIRE(mac.handle(make_cmd("volume", {{"level", 30}, {"muted", true}})).ok);
    REQUIRE(calls.size() == 2);
    REQUIRE(calls[0].back() == "set volume output volume 30 output muted true");
}

TEST_CASE("volume recusa valores inválidos sem executar nada", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "30,true\n");

    REQUIRE_FALSE(mac.handle(make_cmd("volume", {{"level", 101}})).ok);
    REQUIRE_FALSE(mac.handle(make_cmd("volume", {{"level", -1}})).ok);
    REQUIRE_FALSE(mac.handle(make_cmd("volume", {{"level", "30 & beep"}})).ok);
    REQUIRE_FALSE(mac.handle(make_cmd("volume", {{"muted", "sim"}})).ok);
    REQUIRE(calls.empty());
}

TEST_CASE("bateria entende os estados do pmset", "[mac]") {
    struct Case {
        std::string line;
        int percent;
        bool charging;
        bool plugged_in;
    };
    const std::vector<Case> cases = {
        {"84%; discharging; 10:10 remaining", 84, false, false},
        {"50%; charging; 1:00 remaining", 50, true, true},
        {"99%; finishing charge; 0:10 remaining", 99, true, true},
        {"100%; charged; 0:00 remaining", 100, false, true},
        {"80%; AC attached; not charging", 80, false, true},
    };
    for (const Case& c : cases) {
        INFO(c.line);
        Calls calls;
        auto mac = fake_mac(calls, " -InternalBattery-0 (id=1)\t" + c.line + " present: true\n");
        const jarvis::Response resp = mac.handle(make_cmd("bateria"));
        REQUIRE(resp.ok);
        REQUIRE(resp.data["percent"] == c.percent);
        REQUIRE(resp.data["charging"] == c.charging);
        REQUIRE(resp.data["plugged_in"] == c.plugged_in);
    }
}

TEST_CASE("bateria avisa quando não há bateria", "[mac]") {
    Calls calls;
    auto mac = fake_mac(calls, "Now drawing from 'AC Power'\n");
    REQUIRE_FALSE(mac.handle(make_cmd("bateria")).ok);
}

TEST_CASE("avisar passa título e texto como argumentos, sem virar comando", "[mac]") {
    Calls calls;
    jarvis::mac::MacModule mac(
        [&calls](const std::vector<std::string>& a) {
            calls.push_back(a);
            return jarvis::mac::RunResult{0, ""};
        },
        "/x/Jarvis.app");

    const std::string text = "\"; do shell script \"ls\" $(ls) -n";
    REQUIRE(mac.handle(make_cmd("avisar", {{"title", "Jarvis"}, {"text", text}})).ok);
    REQUIRE(calls ==
            Calls{{"/usr/bin/open", "-n", "-g", "/x/Jarvis.app", "--args", "Jarvis", text}});

    calls.clear();
    REQUIRE_FALSE(mac.handle(make_cmd("avisar", {{"title", "Jarvis"}})).ok);
    REQUIRE_FALSE(mac.handle(make_cmd("avisar", {{"title", ""}, {"text", "x"}})).ok);
    REQUIRE_FALSE(mac.handle(make_cmd("avisar", {{"title", "x"}, {"text", 3}})).ok);
    REQUIRE_FALSE(
        mac.handle(make_cmd("avisar", {{"title", "x"}, {"text", std::string(1001, 'a')}})).ok);
    REQUIRE(calls.empty());
}

TEST_CASE("avisar sem o mini-app ou com falha dele responde erro", "[mac]") {
    Calls calls;
    auto without_app = fake_mac(calls, "");
    REQUIRE_FALSE(without_app.handle(make_cmd("avisar", {{"title", "a"}, {"text", "b"}})).ok);
    REQUIRE(calls.empty());

    jarvis::mac::MacModule broken(
        [](const std::vector<std::string>&) { return jarvis::mac::RunResult{1, ""}; }, "/x.app");
    REQUIRE_FALSE(broken.handle(make_cmd("avisar", {{"title", "a"}, {"text", "b"}})).ok);
}

TEST_CASE("run_program devolve a saída e o código, sem interpretar shell", "[mac]") {
    const auto echo = jarvis::mac::run_program({"/bin/echo", "$HOME; ls"});
    REQUIRE(echo.exit_code == 0);
    REQUIRE(echo.output == "$HOME; ls\n");
    REQUIRE(jarvis::mac::run_program({"/nao/existe"}).exit_code != 0);
    REQUIRE(jarvis::mac::run_program({}).exit_code != 0);
}
