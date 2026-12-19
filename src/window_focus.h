#pragma once

#include <memory>
#include <string_view>

bool isGameWindow(std::string_view appId, std::string_view title);

class WindowFocus {
public:
    enum Target { Game, Settings };
    // Sans source de focus fiable on lance le jeu sans capturer les périphériques.
    static std::unique_ptr<WindowFocus> create();
    virtual ~WindowFocus() = default;
    virtual bool focused(Target target = Game) = 0;
};
