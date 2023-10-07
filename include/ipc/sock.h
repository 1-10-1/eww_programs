#pragma once

#include <memory>

#include <fmt/core.h>
#include <nlohmann/json.hpp>

class HyprIPCSocket
{
public:
    static auto createSock1() -> std::unique_ptr<HyprIPCSocket>
    {
        return std::unique_ptr<HyprIPCSocket>(new HyprIPCSocket(
            fmt::format("/tmp/hypr/{}/.socket.sock",
                        getenv("HYPRLAND_INSTANCE_SIGNATURE")),
            "r+"));
    }

    static auto createSock2() -> std::unique_ptr<HyprIPCSocket>
    {
        return std::unique_ptr<HyprIPCSocket>(new HyprIPCSocket(
            fmt::format("/tmp/hypr/{}/.socket2.sock",
                        getenv("HYPRLAND_INSTANCE_SIGNATURE")),
            "r"));
    }

    HyprIPCSocket(HyprIPCSocket const&)                    = delete;
    HyprIPCSocket(HyprIPCSocket&&)                         = delete;
    auto operator=(HyprIPCSocket const&) -> HyprIPCSocket& = delete;
    auto operator=(HyprIPCSocket&&) -> HyprIPCSocket&      = delete;

    ~HyprIPCSocket();

    [[nodiscard]] auto getFile() const -> FILE* { return m_file; }

    auto requestAndGetResponse(std::string const& request) const
        -> nlohmann::json;

    [[nodiscard]] auto read() const -> std::string;

private:
    HyprIPCSocket(std::string_view socketFilePath, char const* mode);

    int m_socketfd;
    FILE* m_file;
};

