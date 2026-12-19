#pragma once
#include "config.h"
#include "pressed_keys.h"

#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <vector>

// Capture (grab) les périphériques concernés et renvoie leurs événements
// modifiés via des périphériques virtuels uinput. Fonctionne sous X11 comme
// sous Wayland, puisque tout se passe au niveau du noyau.
class Remapper {
public:
    explicit Remapper(const std::vector<Mapping> &mappings);
    ~Remapper();
    Remapper(const Remapper &) = delete;
    Remapper &operator=(const Remapper &) = delete;

    bool start();  // true si au moins un périphérique est remappé
    void loop(const std::function<bool()> &shouldContinue, const std::function<bool()> &hasFocus);
    void stop() { m_stop = true; }
    void close();
    bool active() const { return !m_pairs.empty(); }

private:
    struct Pair {
        int dev = -1;  // périphérique réel (capturé)
        int ui = -1;   // périphérique virtuel
        std::string name;
        PressedKeys keys;
    };
    int createVirtual(int devFd, const std::string &name);

    std::map<int, int> m_table;
    std::vector<Pair> m_pairs;
    std::atomic<bool> m_stop{false};
};
