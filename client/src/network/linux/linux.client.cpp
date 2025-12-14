/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Linux Client class implementation
*/

#include "../network.hpp"

#ifndef _WIN32

#include <cerrno>

namespace network {

    static int close_server(int fd)
    {
        ::close(fd);
        return 1;
    }

    static bool resolve_addr_tcp(sockaddr_in &addr, const std::string &ip, uint16_t port)
    {
        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        return inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) == 1;
    }

    static bool resolve_addr_udp(sockaddr_in &addr, const std::string &ip, uint16_t port)
    {
        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        return inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) == 1;
    }

    static int create_tcp_socket()
    {
        int fd = ::socket(AF_INET, SOCK_STREAM, 0);

        if (fd < 0)
            std::perror("socket TCP client");
        return fd;
    }

    static bool connect_tcp(int fd, const sockaddr_in &addr)
    {
        if (::connect(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0) {
            std::perror("connect TCP");
            return false;
        }
        return true;
    }

    static int send_name_packet(int fd, const std::string &name)
    {
        uint8_t len = static_cast<uint8_t>(name.size() > 255 ? 255 : name.size());
        uint8_t pkt[257];

        pkt[0] = 0x01;
        pkt[1] = len;
        if (len > 0)
            std::memcpy(pkt + 2, name.data(), len);
        ::send(fd, pkt, 2 + len, 0);
        return 0;
    }

    static int send_create_packet(int fd, const std::string &name)
    {
        uint8_t len = static_cast<uint8_t>(name.size() > 255 ? 255 : name.size());
        uint8_t pkt[257];

        pkt[0] = 0x02;
        pkt[1] = len;
        if (len > 0)
            std::memcpy(pkt + 2, name.data(), len);
        ::send(fd, pkt, 2 + len, 0);
        return 0;
    }

    static int send_join_packet(int fd, const std::string &code, const std::string &name)
    {
        uint8_t codeLen = static_cast<uint8_t>(code.size() > 255 ? 255 : code.size());
        uint8_t nameLen = static_cast<uint8_t>(name.size() > 255 ? 255 : name.size());
        std::vector<uint8_t> pkt;

        pkt.reserve(2 + codeLen + 1 + nameLen);
        pkt.push_back(0x03);
        pkt.push_back(codeLen);
        pkt.insert(pkt.end(), code.begin(), code.begin() + codeLen);
        pkt.push_back(nameLen);
        pkt.insert(pkt.end(), name.begin(), name.begin() + nameLen);
        ::send(fd, pkt.data(), pkt.size(), 0);
        return 0;
    }

    static int create_udp_socket_nb()
    {
        int s = ::socket(AF_INET, SOCK_DGRAM, 0);
        int flags = 0;

        if (s < 0) {
            std::perror("socket");
            return -1;
        }
        flags = fcntl(s, F_GETFL, 0);
        if (flags < 0 || fcntl(s, F_SETFL, flags | O_NONBLOCK) < 0) {
            std::perror("fcntl O_NONBLOCK");
            ::close(s);
            return -1;
        }
        return s;
    }

    Client::Client() {}

    int Client::register_client(const std::string &ip, int port)
    {
        if (ip.empty())
            return 1;
        _ip = ip;
        if (!port || port <= 0)
            return 1;
        // TCP control channel is the provided port (e.g., 8080). UDP will be set per-lobby later.
        _tcpPort = port;
        _port = 0;            // No UDP port yet; set after CREATE/JOIN via setServerUdpPort
        return 0;
    }

    int Client::tcp_register_name(const std::string &name)
    {
        int fd = create_tcp_socket();
        int res = 0;
        sockaddr_in addr{};

        if (name.empty())
            return 1;
        if (fd < 0)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort))) {
            std::cerr << "Invalid server address for TCP: " << _ip << std::endl;
            return close_server(fd);
        }
        if (!connect_tcp(fd, addr))
            return close_server(fd);
        res = send_name_packet(fd, name);
        ::close(fd);
        return res;
    }

    int Client::tcp_create_game(const std::string &name, std::string &outCode, uint16_t &outUdpPort)
    {
        int fd = create_tcp_socket();
        sockaddr_in addr{};
        char resp[256]{};
        ssize_t rn = 0;
        const std::string prefix = "LOBBY_CREATED:";

        if (name.empty())
            return 1;
        if (fd < 0)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort)))
            return close_server(fd);
        if (!connect_tcp(fd, addr))
            return close_server(fd);
        if (send_create_packet(fd, name) != 0)
            return close_server(fd);
        rn = ::recv(fd, resp, sizeof(resp)-1, 0);
        if (rn <= 0)
            return close_server(fd);
        resp[rn] = '\0';
        std::string s(resp);
        if (s.rfind(prefix, 0) == 0) {
            auto p1 = s.find(':', prefix.size());
            if (p1 != std::string::npos) {
                outCode = s.substr(prefix.size(), p1 - prefix.size());
                outUdpPort = static_cast<uint16_t>(std::stoi(s.substr(p1+1)));
                ::close(fd);
                return 0;
            }
        }
        return close_server(fd);
    }

    int Client::tcp_join_game(const std::string &code, const std::string &name, uint16_t &outUdpPort)
    {
        int fd = create_tcp_socket();
        sockaddr_in addr{};
        char resp[256]{};
        ssize_t rn = 0;
        const std::string prefix = "LOBBY_JOINED:";


        if (code.empty() || name.empty())
            return 1;
        if (fd < 0)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort)))
            return close_server(fd);
        if (!connect_tcp(fd, addr))
            return close_server(fd);
        if (send_join_packet(fd, code, name) != 0)
            return close_server(fd);
        rn = ::recv(fd, resp, sizeof(resp)-1, 0);
        if (rn <= 0)
            return close_server(fd);
        resp[rn] = '\0';
        std::string s(resp);
        if (s.rfind(prefix, 0) == 0) {
            outUdpPort = static_cast<uint16_t>(std::stoi(s.substr(prefix.size())));
            ::close(fd);
            return 0;
        }
        return close_server(fd);
    }

    int Client::tcp_start_game(const std::string &code)
    {
        int fd = create_tcp_socket();
        sockaddr_in addr{};
        std::vector<uint8_t> pkt;
        char resp[64]{};
        ssize_t rn = 0;

        if (fd < 0)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort)))
            return close_server(fd);
        if (!connect_tcp(fd, addr))
            return close_server(fd);
        if (code.empty())
            return close_server(fd);
        uint8_t codeLen = static_cast<uint8_t>(code.size() > 255 ? 255 : code.size());
        pkt.reserve(2 + codeLen);
        pkt.push_back(0x04);
        pkt.push_back(codeLen);
        pkt.insert(pkt.end(), code.begin(), code.begin() + codeLen);
        ::send(fd, pkt.data(), pkt.size(), 0);
        rn = ::recv(fd, resp, sizeof(resp)-1, 0);
        if (rn <= 0)
            return close_server(fd);
        resp[rn] = '\0';
        std::string s(resp);
        ::close(fd);
        return s == "GAME_STARTED" ? 0 : 1;
    }

    int Client::init(void)
    {
        int s = 0;
        if (_ip.empty()) {
            std::cerr << "Client not registered: call register_client(ip, port) first" << std::endl;
            return 1;
        }
        if (_playerName.empty()) {
            std::cerr << "Player name not set: call setPlayerName(name) before init()" << std::endl;
            return 1;
        }
        if (tcp_register_name(_playerName) != 0) {
            std::cerr << "TCP registration failed for player '" << _playerName << "'" << std::endl;
            return 1;
        }
        s = create_udp_socket_nb();
        if (s < 0)
            return 1;
        _socket = s;
        // Pre-resolve server IP with current UDP port (may be 0). Port will be updated by setServerUdpPort().
        if (!resolve_addr_udp(_serverAddr, _ip, static_cast<uint16_t>(_port))) {
            std::cerr << "Invalid server address: " << _ip << std::endl;
            return 1;
        }
        if (_port > 0)
            std::cout << "Client UDP configuré pour " << _ip << ":" << _port << std::endl;
        else
            std::cout << "Client UDP en attente du port lobby (sera défini après CREATE/JOIN)" << std::endl;
        return 0;
    }

    int Client::close(void)
    {
        int rc = 0;
        if (_socket >= 0) {
            rc = ::close(_socket);
            _socket = -1;
        }
        return rc != 0 ? 1 : 0;
    }

    void Client::send_test(void)
    {
        uint8_t test_packet[4] = {0x06, 0xFF, 0x00, 0x00};

        sendto(_socket, reinterpret_cast<const char*>(test_packet), sizeof(test_packet), 0,
            reinterpret_cast<const struct sockaddr*>(&_serverAddr), sizeof(_serverAddr));
    }

    void Client::send_text(const std::string& msg)
    {
        if (msg.empty()) return;
        sendto(_socket, msg.data(), msg.size(), 0,
            reinterpret_cast<const struct sockaddr*>(&_serverAddr), sizeof(_serverAddr));
    }

    void Client::send_inputs(uint8_t flags, uint16_t timestamp)
    {
        uint8_t packet[4] = {
            0x06,
            flags,
            static_cast<uint8_t>((timestamp >> 8) & 0xFF),
            static_cast<uint8_t>(timestamp & 0xFF)
        };

        sendto(_socket, reinterpret_cast<const char*>(packet), sizeof(packet), 0,
            reinterpret_cast<const struct sockaddr*>(&_serverAddr), sizeof(_serverAddr));
    }

    int Client::get_data()
    {
        struct sockaddr_in from{};
        socklen_t fromLen = sizeof(from);
        ssize_t ret = ::recvfrom(_socket, _buffer, sizeof(_buffer), 0,
            reinterpret_cast<struct sockaddr*>(&from), &fromLen);

        if (ret < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN)
                return 0;
            return 0;
        }
        return static_cast<int>(ret);
    }

    uint8_t *Client::getBuffer()
    {
        return _buffer;
    }

    void Client::setPlayerName(const std::string &name)
    {
        _playerName = name;
    }

    void Client::setServerUdpPort(uint16_t port)
    {
        _port = port;
        // Update cached UDP server address with the new port
        _serverAddr.sin_port = htons(port);
        std::cout << "[NET] Switched UDP port to " << port << std::endl;
    }
}

#endif // !_WIN32