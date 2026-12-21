#include "remapper.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <dirent.h>
#include <cstring>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <set>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {

constexpr size_t nlongs(size_t bits) { return (bits + 8 * sizeof(long) - 1) / (8 * sizeof(long)); }

bool testBit(const std::vector<unsigned long> &bits, int n)
{
    return (bits[n / (8 * sizeof(long))] >> (n % (8 * sizeof(long)))) & 1UL;
}

std::vector<unsigned long> getBits(int fd, int type, int max)
{
    std::vector<unsigned long> bits(nlongs(max + 1), 0);
    if (ioctl(fd, EVIOCGBIT(type, bits.size() * sizeof(long)), bits.data()) < 0)
        std::fill(bits.begin(), bits.end(), 0);
    return bits;
}

void sendEvent(int fd, int type, int code, int value)
{
    input_event ev{};
    ev.type = type;
    ev.code = code;
    ev.value = value;
    if (write(fd, &ev, sizeof ev) < 0) {
        // rien à faire : l'événement est perdu, mais on ne bloque pas le jeu
    }
}

std::string err() { return strerror(errno); }

// /dev/input/event*, triés par numéro.
std::vector<std::string> eventDevices()
{
    std::vector<std::pair<int, std::string>> found;
    if (DIR *d = opendir("/dev/input")) {
        while (dirent *e = readdir(d))
            if (strncmp(e->d_name, "event", 5) == 0)
                found.push_back({atoi(e->d_name + 5), std::string("/dev/input/") + e->d_name});
        closedir(d);
    }
    std::sort(found.begin(), found.end());
    std::vector<std::string> out;
    for (auto &f : found) out.push_back(f.second);
    return out;
}

}  // namespace

Remapper::Remapper(const std::vector<Mapping> &mappings)
{
    for (const Mapping &m : mappings)
        if (m.complete())
            m_table[m.from] = m.to;
}

Remapper::~Remapper() { close(); }

int Remapper::createVirtual(int devFd, const std::string &name)
{
    int ui = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (ui < 0)
        return -1;

    std::set<int> targets;
    for (auto [from, to] : m_table)
        if (to != NOTHING)
            targets.insert(to);

    // Touches : celles du périphérique + toutes les cibles possibles
    auto keyBits = getBits(devFd, EV_KEY, KEY_MAX);
    ioctl(ui, UI_SET_EVBIT, EV_KEY);
    for (int k = 0; k <= KEY_MAX; ++k)
        if (testBit(keyBits, k) || targets.count(k))
            ioctl(ui, UI_SET_KEYBIT, k);

    // Mouvements relatifs (souris). Si on envoie un clic, il faut REL_X/Y
    // pour que le périphérique virtuel soit reconnu comme une souris.
    auto evBits = getBits(devFd, 0, EV_MAX);
    auto relBits = getBits(devFd, EV_REL, REL_MAX);
    bool needsRel = std::any_of(targets.begin(), targets.end(), [](int t) { return t >= BTN_MOUSE && t < BTN_JOYSTICK; });
    if (testBit(evBits, EV_REL) || needsRel) {
        ioctl(ui, UI_SET_EVBIT, EV_REL);
        for (int r = 0; r <= REL_MAX; ++r)
            if (testBit(relBits, r))
                ioctl(ui, UI_SET_RELBIT, r);
        if (needsRel) {
            ioctl(ui, UI_SET_RELBIT, REL_X);
            ioctl(ui, UI_SET_RELBIT, REL_Y);
        }
    }

    // Axes absolus (pavés tactiles, manettes intégrées…)
    if (testBit(evBits, EV_ABS)) {
        auto absBits = getBits(devFd, EV_ABS, ABS_MAX);
        ioctl(ui, UI_SET_EVBIT, EV_ABS);
        for (int a = 0; a <= ABS_MAX; ++a) {
            if (!testBit(absBits, a))
                continue;
            uinput_abs_setup setup{};
            setup.code = a;
            if (ioctl(devFd, EVIOCGABS(a), &setup.absinfo) == 0) {
                ioctl(ui, UI_SET_ABSBIT, a);
                ioctl(ui, UI_ABS_SETUP, &setup);
            }
        }
    }

    input_id id{};
    ioctl(devFd, EVIOCGID, &id);
    uinput_setup setup{};
    setup.id = id;
    snprintf(setup.name, UINPUT_MAX_NAME_SIZE, "%s %s", UINPUT_PREFIX, name.c_str());
    if (ioctl(ui, UI_DEV_SETUP, &setup) < 0 || ioctl(ui, UI_DEV_CREATE) < 0) {
        ::close(ui);
        return -1;
    }
    return ui;
}

bool Remapper::start()
{
    const Translator tr;
    for (const std::string &path : eventDevices()) {
        int dev = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (dev < 0)
            continue;

        char nameBuf[256] = {};
        ioctl(dev, EVIOCGNAME(sizeof nameBuf - 1), nameBuf);
        const std::string name = nameBuf;
        if (name.rfind(UINPUT_PREFIX, 0) == 0) {  // un de nos propres périphériques virtuels
            ::close(dev);
            continue;
        }

        auto keyBits = getBits(dev, EV_KEY, KEY_MAX);
        bool relevant = false;
        for (auto [from, to] : m_table)
            if (from >= 0 && from <= KEY_MAX && testBit(keyBits, from))
                relevant = true;
        if (!relevant) {
            ::close(dev);
            continue;
        }

        int ui = createVirtual(dev, name);
        if (ui < 0) {
            logLine(tr("Could not create a virtual device for ", "Impossible de créer le périphérique virtuel pour ")
                    + name + " (" + path + ") " + err());
            ::close(dev);
            continue;
        }
        usleep(50000);  // laisse le temps au système de voir le nouveau périphérique
        if (ioctl(dev, EVIOCGRAB, 1) < 0) {
            logLine(tr("Could not grab ", "Impossible de capturer ") + name + " (" + path + ") " + err());
            ioctl(ui, UI_DEV_DESTROY);
            ::close(ui);
            ::close(dev);
            continue;
        }
        logLine(tr("Remapping enabled on ", "Remappage actif sur ") + name + " (" + path + ")");
        m_pairs.push_back({dev, ui, name, {}});
    }
    if (m_pairs.empty())
        logLine(tr("No devices remapped (missing permissions or no mappings configured)",
                   "Aucun périphérique remappé (droits manquants ou aucune touche configurée)"));
    return !m_pairs.empty();
}

void Remapper::loop(const std::function<bool()> &shouldContinue, const std::function<bool()> &hasFocus)
{
    std::vector<pollfd> fds;
    std::vector<Pair *> owners;
    for (Pair &p : m_pairs) {
        fds.push_back({p.dev, POLLIN, 0});
        owners.push_back(&p);
    }

    using Clock = std::chrono::steady_clock;
    bool enabled = false;
    Clock::time_point nextCheck{};
    auto refreshFocus = [&] {
        bool focused = hasFocus();
        if (enabled && !focused) {
            for (Pair &p : m_pairs) {
                const auto releases = p.keys.cancelMappings();
                for (int code : releases) sendEvent(p.ui, EV_KEY, code, 0);
                if (!releases.empty()) sendEvent(p.ui, EV_SYN, SYN_REPORT, 0);
            }
        }
        enabled = focused;
        nextCheck = Clock::now() + std::chrono::milliseconds(enabled ? 20 : 300);
    };

    input_event buf[64];
    while (!fds.empty() && !m_stop && shouldContinue()) {
        int n = poll(fds.data(), fds.size(), enabled ? 20 : 300);
        if (m_stop) break;
        if (n < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (Clock::now() >= nextCheck) refreshFocus();
        for (size_t i = 0; i < fds.size();) {
            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                const Translator tr;
                logLine(tr("Device disconnected: ", "Périphérique perdu : ") + owners[i]->name);
                fds.erase(fds.begin() + i);
                owners.erase(owners.begin() + i);
                continue;
            }
            if (fds[i].revents & POLLIN) {
                ssize_t len;
                while (!m_stop && (len = read(fds[i].fd, buf, sizeof buf)) > 0) {
                    const int ui = owners[i]->ui;
                    for (size_t k = 0; k < size_t(len) / sizeof(input_event); ++k) {
                        const input_event &ev = buf[k];
                        switch (ev.type) {
                        case EV_KEY: {
                            auto it = m_table.find(ev.code);
                            // Revérifier dès le premier appui après un Alt+Tab.
                            if (ev.value == 1 && it != m_table.end()) refreshFocus();
                            const int target = enabled && it != m_table.end() ? it->second : ev.code;
                            const int code = owners[i]->keys.route(ev.code, ev.value, target);
                            if (code != NOTHING)
                                sendEvent(ui, EV_KEY, code, ev.value);
                            break;
                        }
                        case EV_SYN:
                            sendEvent(ui, EV_SYN, ev.code, ev.value);
                            break;
                        case EV_REL:
                        case EV_ABS:
                            sendEvent(ui, ev.type, ev.code, ev.value);
                            break;
                        default:
                            break;
                        }
                    }
                }
            }
            ++i;
        }
    }
}

void Remapper::close()
{
    for (Pair &p : m_pairs) {
        ioctl(p.dev, EVIOCGRAB, 0);
        ::close(p.dev);
        ioctl(p.ui, UI_DEV_DESTROY);
        ::close(p.ui);
    }
    m_pairs.clear();
}
