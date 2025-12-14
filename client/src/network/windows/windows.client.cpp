/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Windows Client class implementation file
*/

#include "../network.hpp"
#ifdef _WIN32

namespace network {
    using std::string;

    static bool resolve_addr_tcp(sockaddr_in &addr, const std::string &ip, uint16_t port)
    {
        IN_ADDR ina{};

        std::memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        if (InetPton(AF_INET, ip.c_str(), &ina) != 1)
            return false;
        addr.sin_addr.s_addr = ina.S_un.S_addr;
        return true;
    }

    static bool resolve_addr_udp(sockaddr_in &addr, const std::string &ip, uint16_t port)
    {
        return resolve_addr_tcp(addr, ip, port);
    }

    static SOCKET create_tcp_socket()
    {
        SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if (s == INVALID_SOCKET)
            std::cerr << "TCP socket() failed: " << WSAGetLastError() << std::endl;
        return s;
    }

    static bool connect_tcp(SOCKET s, const sockaddr_in &addr)
    {
        if (::connect(s, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0) {
            std::cerr << "connect(TCP) failed: " << WSAGetLastError() << std::endl;
            return false;
        }
        return true;
    }

    static int send_name_packet(SOCKET s, const std::string &name)
    {
        uint8_t len = static_cast<uint8_t>(name.size() > 255 ? 255 : name.size());
        uint8_t pkt[257];

        pkt[0] = 0x01;
        pkt[1] = len;
        if (len > 0)
            std::memcpy(pkt + 2, name.data(), len);
        ::send(s, reinterpret_cast<const char*>(pkt), static_cast<int>(2 + len), 0);
        return 0;
    }

    static SOCKET create_udp_socket_nb()
    {
        SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        u_long mode = 1;

        if (s == INVALID_SOCKET) {
            std::cerr << "socket() failed: " << WSAGetLastError() << std::endl;
            return INVALID_SOCKET;
        }
        if (ioctlsocket(s, FIONBIO, &mode) != 0) {
            std::cerr << "ioctlsocket(FIONBIO) failed: " << WSAGetLastError() << std::endl;
            ::closesocket(s);
            return INVALID_SOCKET;
        }
        return s;
    }

    static int send_create_packet(SOCKET s, const std::string &name)
    {
        uint8_t len = static_cast<uint8_t>(name.size() > 255 ? 255 : name.size());
        uint8_t pkt[257];

        pkt[0] = 0x02;
        pkt[1] = len;
        if (len > 0)
            std::memcpy(pkt + 2, name.data(), len);
        ::send(s, reinterpret_cast<const char*>(pkt), static_cast<int>(2 + len), 0);
        return 0;
    }

    static int send_join_packet(SOCKET s, const std::string &code, const std::string &name)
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
        ::send(s, reinterpret_cast<const char*>(pkt.data()), static_cast<int>(pkt.size()), 0);
        return 0;
    }

    Client::Client()
    {
        WSADATA wsaData;
        int wsaRes = WSAStartup(MAKEWORD(2, 2), &wsaData);

        if (wsaRes == 0) {
            _wsaStarted = true;
        } else {
            std::cerr << "WSAStartup failed: " << wsaRes << std::endl;
        }
    }

    int Client::register_client(const std::string &ip, int port)
    {
        if (ip.empty())
            return 1;
        _ip = ip;
        if (!port || port <= 0)
            return 1;
        // TCP control channel is the provided port (e.g., 8080). UDP will be set per-lobby later via setServerUdpPort.
        _tcpPort = port;
        _port = 0;
        return 0;
    }

    int Client::tcp_register_name(const std::string &name)
    {
        SOCKET s = create_tcp_socket();
        sockaddr_in addr{};
        int res = 0;

        if (name.empty())
            return 1;
        if (s == INVALID_SOCKET)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort))) {
            std::cerr << "Invalid server address for TCP: " << _ip << std::endl;
            ::closesocket(s);
            return 1;
        }
        if (!connect_tcp(s, addr)) {
            ::closesocket(s);
            return 1;
        }
        res = send_name_packet(s, name);
        ::closesocket(s);
        return res;
    }

    int Client::init(void)
    {
        SOCKET s = create_udp_socket_nb();

        if (s == INVALID_SOCKET)
            return 1;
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
        _socket = s;
        // Pre-resolve server IP with current UDP port (may be 0). Port gets updated by setServerUdpPort().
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

        if (_socket != INVALID_SOCKET) {
            rc = ::closesocket(_socket);
            _socket = INVALID_SOCKET;
        }
        if (_wsaStarted) {
            WSACleanup();
            _wsaStarted = false;
        }
        return rc != 0 ? 1 : 0;
    }

    void Client::send_test(void)
    {
        uint8_t test_packet[4] = {0x06, 0xFF, 0x00, 0x00};

        sendto(_socket, reinterpret_cast<const char*>(test_packet), sizeof(test_packet), 0,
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

    void Client::send_text(const std::string& msg)
    {
        if (msg.empty()) return;
        ::sendto(_socket, msg.data(), static_cast<int>(msg.size()), 0,
            reinterpret_cast<const struct sockaddr*>(&_serverAddr), sizeof(_serverAddr));
    }

    int Client::get_data()
    {
        struct sockaddr_in from{};
        int fromLen = sizeof(from);
        int ret = ::recvfrom(_socket, reinterpret_cast<char*>(_buffer), (int)sizeof(_buffer), 0,
            reinterpret_cast<struct sockaddr*>(&from), &fromLen);
        int err = 0;

        if (ret == SOCKET_ERROR) {
            err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK)
                return 0;
        }
        return ret;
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
        _serverAddr.sin_port = htons(port);
        std::cout << "[NET] Switched UDP port to " << port << std::endl;
    }

    int Client::tcp_create_game(const std::string &name, std::string &outCode, uint16_t &outUdpPort)
    {
        SOCKET s = create_tcp_socket();
        sockaddr_in addr{};
        char resp[256]{};
        int rn = 0;
        const std::string prefix = "LOBBY_CREATED:";

        if (name.empty())
            return 1;
        if (s == INVALID_SOCKET)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort))) {
            ::closesocket(s);
            return 1;
        }
        if (!connect_tcp(s, addr)) {
            ::closesocket(s);
            return 1;
        }
        if (send_create_packet(s, name) != 0) {
            ::closesocket(s);
            return 1;
        }
        rn = ::recv(s, resp, sizeof(resp) - 1, 0);
        if (rn <= 0) {
            ::closesocket(s);
            return 1;
        }
        resp[rn] = '\0';
        std::string sResp(resp);
        if (sResp.rfind(prefix, 0) == 0) {
            auto p1 = sResp.find(':', prefix.size());
            if (p1 != std::string::npos) {
                outCode = sResp.substr(prefix.size(), p1 - prefix.size());
                outUdpPort = static_cast<uint16_t>(std::stoi(sResp.substr(p1 + 1)));
                ::closesocket(s);
                return 0;
            }
        }
        ::closesocket(s);
        return 1;
    }

    int Client::tcp_join_game(const std::string &code, const std::string &name, uint16_t &outUdpPort)
    {
        SOCKET s = create_tcp_socket();
        sockaddr_in addr{};
        char resp[256]{};
        int rn = 0;
        const std::string prefix = "LOBBY_JOINED:";

        if (code.empty() || name.empty())
            return 1;
        if (s == INVALID_SOCKET)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort))) {
            ::closesocket(s);
            return 1;
        }
        if (!connect_tcp(s, addr)) {
            ::closesocket(s);
            return 1;
        }
        if (send_join_packet(s, code, name) != 0) {
            ::closesocket(s);
            return 1;
        }
        rn = ::recv(s, resp, sizeof(resp) - 1, 0);
        if (rn <= 0) {
            ::closesocket(s);
            return 1;
        }
        resp[rn] = '\0';
        std::string sResp(resp);
        if (sResp.rfind(prefix, 0) == 0) {
            outUdpPort = static_cast<uint16_t>(std::stoi(sResp.substr(prefix.size())));
            ::closesocket(s);
            return 0;
        }
        ::closesocket(s);
        return 1;
    }

    int Client::tcp_start_game(const std::string &code)
    {
        SOCKET s = create_tcp_socket();
        sockaddr_in addr{};
        std::vector<uint8_t> pkt;
        char resp[64]{};
        int rn = 0;

        if (s == INVALID_SOCKET)
            return 1;
        if (!resolve_addr_tcp(addr, _ip, static_cast<uint16_t>(_tcpPort))) {
            ::closesocket(s);
            return 1;
        }
        if (!connect_tcp(s, addr)) {
            ::closesocket(s);
            return 1;
        }
        if (code.empty()) {
            ::closesocket(s);
            return 1;
        }
        uint8_t codeLen = static_cast<uint8_t>(code.size() > 255 ? 255 : code.size());
        pkt.reserve(2 + codeLen);
        pkt.push_back(0x04);
        pkt.push_back(codeLen);
        pkt.insert(pkt.end(), code.begin(), code.begin() + codeLen);
        ::send(s, reinterpret_cast<const char*>(pkt.data()), static_cast<int>(pkt.size()), 0);
        rn = ::recv(s, resp, sizeof(resp) - 1, 0);
        if (rn <= 0) {
            ::closesocket(s);
            return 1;
        }
        resp[rn] = '\0';
        std::string sResp(resp);
        ::closesocket(s);
        return sResp == "GAME_STARTED" ? 0 : 1;
    }

}

#endif // _WIN32
