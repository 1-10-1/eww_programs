#include <csignal>
#include <cstddef>
#include <sys/socket.h>
#include <sys/un.h>

#include <array>

#include <fmt/core.h>

#if DEBUG && 0
#    error Dont build in debug mode.
#endif

static int sockfd { -1 };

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
    if (sockfd != -1)
    {
        close(sockfd);
    };

    fmt::print("\nClosing socket and exitting..\n");

    exit(1);
}

auto main() -> int
{
    struct sigaction sigIntHandler
    {
    };

    sigIntHandler.sa_handler = sig_handler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, nullptr);

    const std::string sockfile =
        fmt::format("/tmp/hypr/{}/.socket2.sock", getenv("HYPRLAND_INSTANCE_SIGNATURE"));

    int sockfd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (sockfd == -1)
    {
        fmt::print("Error creating the socket.\n");
        return 1;
    }

    sockaddr_un address { .sun_family = AF_UNIX };
    strcpy(address.sun_path, sockfile.c_str());

    if (connect(sockfd, (sockaddr*)&address, sizeof(address)) == -1)
    {
        fmt::print("Error connecting.\n");
        close(sockfd);
        return 1;
    }

    size_t n {};
    std::string msg;
    msg.resize(250);

    while (true)
    {
        memset(msg.data(), 0, msg.length());

        n = read(sockfd, msg.data(), msg.size());

        if (n < 0)
        {
            fmt::print("Error\n");
            break;
        }

        if (n == 0)
        {
            break;
        }

        constexpr std::string_view delimiter = ">>";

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

    close(sockfd);
}
