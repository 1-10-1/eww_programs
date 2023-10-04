#include <algorithm>
#include <csignal>
#include <cstddef>
#include <sys/socket.h>
#include <sys/un.h>

#include <array>
#include <chrono>
#include <thread>

#include <fmt/core.h>

#if DEBUG
#    error Dont build in debug mode.
#endif

struct Icon
{
    inline static constexpr std::string_view active { "󰄯" },
        inactive { "󰄰" };
};

void update_workspace(size_t active_workspace)
{
    static std::array<std::string_view, 5> icons;

    icons.fill(Icon::inactive);

    for (size_t i = 0; i < icons.size(); ++i)
    {
        if (active_workspace - 1 == i)
        {
            icons[i] = Icon::active;
        }
    }

    system(fmt::format("echo '(box (label :text \"{}  {}  {}  {}  {}\" ))'",
                       icons[0],
                       icons[1],
                       icons[2],
                       icons[3],
                       icons[4])
               .c_str());
}

void sig_handler(int /* unused */)
{
    fmt::print("\nClosing socket and exitting..\n");

    exit(1);
}

auto main() -> int
{
    using namespace std::chrono_literals;

    sockaddr_un addr {};
    int socketfd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (socketfd == -1)
    {
        fmt::println("Socket connection failed");
        return 1;
    }

    addr.sun_family = AF_UNIX;

    std::string socketPath = fmt::format(
        "/tmp/hypr/{}/.socket2.sock", getenv("HYPRLAND_INSTANCE_SIGNATURE"));

    strncpy(static_cast<char*>(addr.sun_path),
            socketPath.c_str(),
            sizeof(addr.sun_path) - 1);

    addr.sun_path[sizeof(addr.sun_path) - 1] = 0;

    int l = sizeof(struct sockaddr_un);

    if (connect(socketfd, reinterpret_cast<sockaddr*>(&addr), l) == -1)
    {
        fmt::println("Hyprland IPC: Unable to connect?");
        return 1;
    }

    auto* file = fdopen(socketfd, "r");

    std::array<char, 1024> buffer {};

    while (true)
    {
        memset(buffer.data(), 0, buffer.size());

        auto const* recievedCharPtr =
            fgets(buffer.data(), buffer.size(), file);

        if (recievedCharPtr == nullptr)
        {
            std::this_thread::sleep_for(1ms);
            continue;
        }

        constexpr std::string_view delimiter = ">>";

        std::string msg(buffer.data());

        auto delimiter_pos = msg.find(delimiter);

        std::string event = msg.substr(0, delimiter_pos);

        if (event != "workspace")
        {
            continue;
        }

        std::string data = msg.substr(event.size() + delimiter.size(),
                                      msg.find_first_of('\n'));

        update_workspace(static_cast<size_t>(atoi(data.c_str())));
    }
}
