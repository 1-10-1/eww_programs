#include <array>
#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

#include "ipc/sock.h"

#include <fmt/core.h>
#include <nlohmann/json.hpp>

#if DEBUG
#    error Dont build in debug mode.
#endif

using namespace std::chrono_literals;

using json = nlohmann::json;

constexpr int kNumWorkspaces = 5;

namespace icons
{
    inline static constexpr std::string_view active { "󰄯" },
        inactive { "󰄰" };
};

void echo_workspaces(size_t active_workspace)
{
    static std::array<std::string_view, kNumWorkspaces> icons;

    icons.fill(icons::inactive);

    if (active_workspace <= kNumWorkspaces)
    {
        icons[active_workspace - 1] = icons::active;
    }

    std::string eww_literal = "(box :orientation \"h\" "
                              ":spacing 5 :space-evenly \"false\" ";

    for (int i = 0; i < kNumWorkspaces; ++i)
    {
        eww_literal.append(fmt::format(
            "(button :class \"workspaces\" :onclick \"hyprctl dispatch workspace {}\"	\"{}\") ",
            i + 1,
            icons[i]));
    }

    eww_literal.append(")");

    system(fmt::format("echo '{}'", eww_literal).c_str());
}

auto main() -> int
{
    std::unique_ptr<HyprIPCSocket> hyprSock2;

    try
    {
        hyprSock2 = HyprIPCSocket::createSock2();

        int initialWorkspace =
            HyprIPCSocket::createSock1()->requestAndGetResponse(
                "activeworkspace")["id"];

        echo_workspaces(initialWorkspace);
    }
    catch (std::runtime_error const& err)
    {
        fmt::println("Couldn't connect to the sockets: '{}'", err.what());
        exit(1);
    }

    while (true)
    {
        std::string msg = hyprSock2->read();

        if (msg.empty())
        {
            std::this_thread::sleep_for(1ms);
            continue;
        }

        constexpr std::string_view delimiter = ">>";

        auto delimiter_pos = msg.find(delimiter);

        std::string event = msg.substr(0, delimiter_pos);

        if (event != "workspace")
        {
            continue;
        }

        std::string data = msg.substr(event.size() + delimiter.size());

        echo_workspaces(static_cast<size_t>(atoi(data.c_str())));
    }
}
