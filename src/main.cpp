#include <csignal>
#include <cstddef>
#include <sys/socket.h>
#include <sys/un.h>

#include <array>
#include <chrono>
#include <thread>

#include <fmt/core.h>

#if DEBUG && 0
#    error Dont build in debug mode.
#endif

static constexpr std::array icons { "󰄰", "󰄰", "󰄰", "󰄰", "󰄰",
                                    "󰄯", "󰄯", "󰄯", "󰄯", "󰄯" };

void update_workspace(int active_workspace)
{
    std::array icons_indices = { 0, 1, 2, 3, 4 };

    icons_indices[active_workspace - 1] = icons_indices[active_workspace - 1] + 5;
    system(fmt::format("echo '(box (label :text \"{}  {}  {}  {}  {}\" ))'",
                       icons[icons_indices[0]],
                       icons[icons_indices[1]],
                       icons[icons_indices[2]],
                       icons[icons_indices[3]],
                       icons[icons_indices[4]])
               .c_str());
}

void sig_handler(int s)
{
    fmt::print("\nClosing socket and exitting..\n");

    exit(1);
}

auto main() -> int
{
    char const* HIS = getenv("HYPRLAND_INSTANCE_SIGNATURE");

    struct sockaddr_un addr;
    int socketfd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (socketfd == -1)
    {
        fmt::println("Socket connection failed");
        return 1;
    }

    addr.sun_family = AF_UNIX;

    // socket path
    std::string socketPath = "/tmp/hypr/" + std::string(HIS) + "/.socket2.sock";

    strncpy(addr.sun_path, socketPath.c_str(), sizeof(addr.sun_path) - 1);

    addr.sun_path[sizeof(addr.sun_path) - 1] = 0;

    int l = sizeof(struct sockaddr_un);

    if (connect(socketfd, (struct sockaddr*)&addr, l) == -1)
    {
        fmt::println("Hyprland IPC: Unable to connect?");
        return 1;
    }

    auto* file = fdopen(socketfd, "r");

    std::array<char, 1024> buffer {};

    while (true)
    {
        memset(buffer.data(), 0, buffer.size());

        auto* recievedCharPtr = fgets(buffer.data(), 1024, file);

        if (recievedCharPtr == nullptr)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }

        constexpr std::string_view delimiter = ">>";

        std::string msg(buffer.data());

        auto delimiter_loc = msg.find(delimiter);

        std::string event = msg.substr(0, delimiter_loc);

        if (event == "activewindowv2")
        {
            continue;
        }

        std::string data =
            msg.substr(msg.find(">>") + delimiter.size(),
                       msg.find_first_of('\n') - delimiter.size() - event.size());

        if (event == "workspace")
        {
            update_workspace(atoi(data.c_str()));
        }
    }
}
