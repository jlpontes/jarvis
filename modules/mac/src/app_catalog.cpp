#include "app_catalog.hpp"

#include <algorithm>

namespace jarvis::mac {

namespace {

// Minúsculas só para A-Z: letras com acento ficam como vieram (por isso os apelidos abaixo
// trazem as duas formas, como "música" e "musica").
std::string lower_ascii(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](char c) {
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    });
    return text;
}

}  // namespace

const std::vector<App>& app_catalog() {
    static const std::vector<App> catalog = {
        {"Safari", "com.apple.Safari", {}},
        {"Google Chrome", "com.google.Chrome", {"chrome"}},
        {"Notas", "com.apple.Notes", {"notes"}},
        {"Lembretes", "com.apple.reminders", {"reminders"}},
        {"Calendário", "com.apple.iCal", {"calendario", "calendar", "agenda"}},
        {"Mail", "com.apple.mail", {"email", "e-mail"}},
        {"Mensagens", "com.apple.MobileSMS", {"messages"}},
        {"Música", "com.apple.Music", {"musica", "music", "apple music"}},
        {"Spotify", "com.spotify.client", {}},
        {"Fotos", "com.apple.Photos", {"photos"}},
        {"Mapas", "com.apple.Maps", {"maps"}},
        {"Calculadora", "com.apple.calculator", {"calculator"}},
        {"Finder", "com.apple.finder", {}},
        {"VS Code", "com.microsoft.VSCode", {"vscode", "visual studio code"}},
        {"Telegram", "ru.keepcoder.Telegram", {}},
        {"WhatsApp", "net.whatsapp.WhatsApp", {"zap"}},
    };
    return catalog;
}

std::optional<App> find_app(const std::string& name) {
    const std::string wanted = lower_ascii(name);
    for (const App& app : app_catalog()) {
        const bool by_label = lower_ascii(app.label) == wanted;
        const bool by_alias =
            std::find(app.aliases.begin(), app.aliases.end(), wanted) != app.aliases.end();
        if (by_label || by_alias) {
            return app;
        }
    }
    return std::nullopt;
}

}  // namespace jarvis::mac
