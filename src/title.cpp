#include <array>
#include <chrono>
#include <string>
#include <thread>

#include "ipc/sock.h"

#include <fmt/core.h>

#include <nlohmann/json.hpp>

#if DEBUG
#    error Dont build in debug mode.
#endif

using namespace std::chrono_literals;
using namespace nlohmann::literals;

using json = nlohmann::json;

auto main() -> int
{
    std::unique_ptr<HyprIPCSocket> hyprSock1;
    std::unique_ptr<HyprIPCSocket> hyprSock2;

    try
    {
        hyprSock1 = HyprIPCSocket::createSock1();
        hyprSock2 = HyprIPCSocket::createSock2();
    }
    catch (std::runtime_error const& err)
    {
        fmt::println("Couldn't connect to the sockets: '{}'", err.what());
        exit(1);
    }

    json initial_title = hyprSock1->requestAndGetResponse("activeworkspace");

    system(
        fmt::format("echo '{}'",
                    static_cast<std::string>(initial_title["lastwindowtitle"]))
            .c_str());

    while (true)
    {
        std::string msg = hyprSock2->read();

        if (msg.empty() || !msg.starts_with("activewindow>>"))
        {
            std::this_thread::sleep_for(1ms);
            continue;
        }

        constexpr std::string_view delimiter = ">>";

        auto delimiter_pos = msg.find(delimiter);

        std::string event = msg.substr(0, delimiter_pos);

        size_t dataBeginPos  = event.size() + delimiter.size();
        size_t titleBeginPos = msg.find_first_of(',', dataBeginPos);

        std::string data = msg.substr(titleBeginPos + 1);

        system(fmt::format("echo '{}'", data).c_str());
    };
}
