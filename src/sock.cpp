#include "ipc/sock.h"

#include <array>

#include <sys/socket.h>
#include <sys/un.h>

using json = nlohmann::json;

HyprIPCSocket::HyprIPCSocket(std::string_view socketFilePath, char const* mode)
    : m_socketfd(socket(AF_UNIX, SOCK_STREAM, 0))
{
    sockaddr_un addr {};

    if (m_socketfd == -1)
    {
        throw std::runtime_error("Socket creation failed.");
    }

    addr.sun_family = AF_UNIX;

    strncpy(static_cast<char*>(addr.sun_path),
            socketFilePath.data(),
            sizeof(addr.sun_path) - 1);

    addr.sun_path[sizeof(addr.sun_path) - 1] = 0;

    if (connect(m_socketfd,
                reinterpret_cast<sockaddr*>(&addr),
                sizeof(struct sockaddr_un)) == -1)
    {
        throw std::runtime_error("Socket connection failed.");
    }

    m_file = fdopen(m_socketfd, mode);
}

HyprIPCSocket::~HyprIPCSocket()
{
    if (m_file != nullptr)
    {
        fclose(m_file);
    }

    if (m_socketfd != 0)
    {
        close(m_socketfd);
    }
}

auto HyprIPCSocket::requestAndGetResponse(std::string const& request) const
    -> json
{
    std::array<char, 512> buffer {};

    fprintf(m_file, "%s", ("j/" + request).data());
    fflush(m_file);

    std::string response;
    response.reserve(1024);

    while (fgets(buffer.data(), sizeof(buffer), m_file) != nullptr)
    {
        response.append(buffer.data());
        buffer.fill(0);
    }

    // Remove the newline
    if (!response.empty() && response.back() == '\n')
    {
        response.pop_back();
    }

    return json::parse(response);
}

auto HyprIPCSocket::read() const -> std::string
{
    std::array<char, 512> buffer {};

    if (fgets(buffer.data(), buffer.size(), m_file) == nullptr)
    {
        return "";
    }

    std::string response = buffer.data();

    // Remove the newline
    if (!response.empty() && response.back() == '\n')
    {
        response.pop_back();
    }

    return response;
}
