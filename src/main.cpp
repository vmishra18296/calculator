#include <QApplication>
#include "calculator.h"

#include <arpa/inet.h>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <limits.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static bool hasValidWaylandDisplay()
{
    const char *waylandDisplay = std::getenv("WAYLAND_DISPLAY");
    const char *xdgRuntime = std::getenv("XDG_RUNTIME_DIR");
    if (!waylandDisplay || !xdgRuntime) {
        return false;
    }

    std::string path = std::string(xdgRuntime) + "/" + waylandDisplay;
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

static bool isXDisplayReachable(const char *display)
{
    if (!display || display[0] == '\0') {
        return false;
    }

    std::string value(display);
    if (value[0] == ':') {
        return true;
    }

    auto colon = value.find(':');
    if (colon == std::string::npos) {
        return false;
    }

    std::string host = value.substr(0, colon);
    std::string screen = value.substr(colon + 1);
    if (screen.empty()) {
        return false;
    }

    int displayNumber = std::atoi(screen.c_str());
    if (displayNumber < 0) {
        return false;
    }

    std::string port = std::to_string(6000 + displayNumber);
    struct addrinfo hints = {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *result = nullptr;
    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &result) != 0) {
        return false;
    }

    bool reachable = false;
    for (struct addrinfo *rp = result; rp != nullptr; rp = rp->ai_next) {
        int sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == -1) {
            continue;
        }

        if (connect(sock, rp->ai_addr, rp->ai_addrlen) == 0) {
            reachable = true;
            close(sock);
            break;
        }

        close(sock);
    }

    freeaddrinfo(result);
    return reachable;
}

static bool hasLocalXSocket()
{
    struct stat st;
    return stat("/tmp/.X11-unix/X0", &st) == 0;
}

int main(int argc, char *argv[])
{
    const char *qtPlatform = std::getenv("QT_QPA_PLATFORM");
    const char *display = std::getenv("DISPLAY");
    const char *waylandDisplay = std::getenv("WAYLAND_DISPLAY");

    bool displayAvailable = false;
    if (qtPlatform && std::strlen(qtPlatform) > 0) {
        displayAvailable = true;
    } else if (hasValidWaylandDisplay()) {
        displayAvailable = true;
    } else if (display && std::strlen(display) > 0 && isXDisplayReachable(display)) {
        displayAvailable = true;
    } else if (hasLocalXSocket()) {
        std::cerr << "Remote DISPLAY is not reachable. Switching to local X display :0.\n";
        qputenv("DISPLAY", QByteArray(":0"));
        qputenv("QT_QPA_PLATFORM", QByteArray("xcb"));
        displayAvailable = true;
    }

    if (!displayAvailable) {
        std::cerr << "No usable graphical display detected.\n"
                  << "  DISPLAY=" << (display ? display : "(unset)") << "\n"
                  << "  WAYLAND_DISPLAY=" << (waylandDisplay ? waylandDisplay : "(unset)") << "\n"
                  << "Falling back to QT_QPA_PLATFORM=offscreen.\n";
        qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    }

    QApplication app(argc, argv);
    CalculatorWindow window;
    window.show();
    return app.exec();
}
