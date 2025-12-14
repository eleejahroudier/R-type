/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Wed, Sep, 2025                                                     *
 * Title           - Mirro_                                                        *
 * Description     -                                                                    *
 *     server with enemy system                                                         *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *             ███████╗██████╗ ██╗████████╗███████╗ ██████╗██╗  ██╗                     *
 *             ██╔════╝██╔══██╗██║╚══██╔══╝██╔════╝██╔════╝██║  ██║                     *
 *             █████╗  ██████╔╝██║   ██║   █████╗  ██║     ███████║                     *
 *             ██╔══╝  ██╔═══╝ ██║   ██║   ██╔══╝  ██║     ██╔══██║                     *
 *             ███████╗██║     ██║   ██║   ███████╗╚██████╗██║  ██║                     *
 *             ╚══════╝╚═╝     ╚═╝   ╚═╝   ╚══════╝ ╚═════╝╚═╝  ╚═╝                     *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

/**
 * @file server.hpp
 * @brief Server implementation for networked game with UDP protocol.
 *
 * This file contains the Server class declaration which handles:
 * - UDP socket management (cross-platform)
 * - Client connections and communications
 * - Game state synchronization
 * - Input processing from clients
 * - Entity management (players, enemies, projectiles)
 */

#ifndef _SERVER_HPP
#define _SERVER_HPP

#include <iostream>
#include <vector>
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <string>
#include <cstdint>
#include <chrono>
#include <thread>
#include <unordered_map>

// Cross-platform sockets
#ifdef _WIN32
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <unistd.h>
    #include <errno.h>
#endif

#include "../inputshandling/inputs_checking.hpp"
#include "../../ecs/components/components.hpp"
#include "../../ecs/system/systems.hpp"

/**
 * @class Server
 * @brief Main server class for managing multiplayer game sessions.
 *
 * Handles UDP socket communication, client management, game state updates,
 * and synchronization between multiple clients in a networked game environment.
 */
class ServerBase {
public:
    /**
     * @brief Constructor - initializes the server instance.
     */
    ServerBase();
    
    /**
     * @brief Destructor - cleans up resources and closes connections.
     */
    virtual ~ServerBase();
    
    /**
     * @brief Initialize the server socket and bind to port.
     * @return true if initialization succeeded, false otherwise.
     */
    bool initialize();
    
    /**
     * @brief Main server loop - handles incoming data and game updates.
     */
    void run();

    // Explicit shutdown to clean resources safely (call before object destruction)
    void cleanup();

protected:
    /* ============================================================================
     * CONSTANTS
     * ============================================================================ */
    
    /** @brief UDP listening port (0 = ephemeral, per-lobby sockets provide actual ports) */
    static constexpr uint16_t PORT = 0;
    /** @brief TCP port for pre-session registration (main control channel) */
    static constexpr uint16_t TCP_PORT = 8080;
    
    /** @brief Maximum number of concurrent clients */
    static constexpr uint32_t MAX_CLIENTS = 4;
    
    /** @brief Buffer size for incoming/outgoing packets */
    static constexpr uint32_t BUFFER_SIZE = 1024;
    
    /** @brief Polling timeout in milliseconds */
    static constexpr int32_t POLL_TIMEOUT_MS = 100;
    /** @brief Client inactivity timeout (seconds). If no packets in this window, client is considered disconnected. */
    static constexpr int CLIENT_TIMEOUT_SEC = 12;
    /** @brief Grace period after a game starts before ending due to zero players (seconds). */
    static constexpr int NO_PLAYER_GRACE_SEC = 5;

    /* ============================================================================
     * SOCKET MANAGEMENT
     * ============================================================================ */
    
#ifdef _WIN32
    /** @brief Windows socket handle */
    SOCKET socket = INVALID_SOCKET;
    /** @brief Windows TCP socket for registration */
    SOCKET tcpSocket = INVALID_SOCKET;
    
    /** @brief Flag indicating if WSA was successfully started */
    bool wsaStarted = false;
#else
    /** @brief Unix socket file descriptor */
    int socket = -1;
    /** @brief TCP socket for registration */
    int tcpSocket = -1;
#endif

    /* ============================================================================
     * SERIALIZATION METHODS
     * ============================================================================ */
    
    /**
     * @brief Serialize a player component to binary format.
     * @param player Player component to serialize.
     * @return Vector of bytes representing the serialized player.
     */
    std::vector<uint8_t> serializePlayer(const ecs::components::Player& player);
    
    /**
     * @brief Serialize the entire game state to binary format.
     * @return Vector of bytes representing the complete game state.
     */
    std::vector<uint8_t> serializeGameStateBinary();
    
    /**
     * @brief Serialize all projectiles and append to packet.
     * @param packet Reference to the packet vector to append data to.
     */
    void serializeProjectilesBinary(std::vector<uint8_t> &packet);
    
    /**
     * @brief Send the binary game state to all connected clients.
     */
    void sendBinaryGameState();

    /* ============================================================================
     * GAME STATE DATA
     * ============================================================================ */
    
    /** @brief Map of client IDs to their socket addresses */
    std::unordered_map<uint32_t, sockaddr_in> clients;
    /** @brief Last time we saw activity from a given client (by id). */
    std::unordered_map<uint32_t, std::chrono::steady_clock::time_point> clientLastSeen;
    
    /** @brief Map of player IDs to their Player components */
    std::unordered_map<uint32_t, ecs::components::Player> players;
    
    /** @brief Map of enemy IDs to their Enemy components */
    std::unordered_map<uint32_t, ecs::components::Enemy> enemies;
    
    /** @brief Vector of all active projectiles in the game */
    std::vector<ecs::components::Projectile> projectiles;
    
    /** @brief Queue of pending input actions to process */
    std::vector<PlayerInputAction> pendingInputs;
    
    /** @brief Base movement speed for players */
    float basePlayerSpeed = 450.f;

    /** @brief Tracks the last input flags per player to detect edge presses (e.g., weapon switch). */
    std::unordered_map<uint32_t, uint8_t> lastInputFlags;

    /**
     * @brief Pending player names keyed by IPv4 address (network order) from TCP registration.
     *        Vector to support multiple clients behind the same NAT/IP; names are consumed per new UDP endpoint.
     */
    std::unordered_map<uint32_t, std::vector<std::string>> pendingNamesByIp;

    /** @brief When false, the server waits for a TCP registration before processing UDP gameplay. */
    bool udpEnabled = false;

    /* =========================================================================
     * LOBBY MANAGEMENT (multi-lobby creation, single active game)
     * ========================================================================= */
    struct LobbyMeta {
        uint32_t creatorIp{0};
        bool started{false};
        // Per-lobby UDP details (created at CREATE, used at START)
        int udpFd{-1};
        uint16_t udpPort{0};
        // Dedicated UDP listener thread for this lobby
        std::thread udpThread;
        std::atomic<bool> udpThreadRunning{false};
    };
    /** @brief All created lobbies keyed by code. */
    std::unordered_map<std::string, LobbyMeta> lobbies;
    /** @brief Mapping of client IP -> lobby code they created or joined. */
    std::unordered_map<uint32_t, std::string> lobbyByIp;
    /** @brief Mapping of clientId (UDP) -> lobby code; stable even if multiple clients share same IP. */
    std::unordered_map<uint32_t, std::string> lobbyByClientId;
    /** @brief Mapping of endpoint (ip:port packed into uint64) -> lobby code (disambiguates multiple clients behind same IP). */
    std::unordered_map<uint64_t, std::string> lobbyByEndpoint;
    /** @brief Currently started lobby code (only one active game at a time). */
    std::string currentLobbyCode;
    /** @brief Timestamp of the current game start; used for zero-player grace. */
    std::chrono::steady_clock::time_point currentGameStart{};

    /* ============================================================================
     * GAME SYSTEMS
     * ============================================================================ */
    
    /** @brief Enemy system for spawning and updating enemies */
    ecs::systems::EnemySystem enemySystem;

    /* ============================================================================
     * NETWORK & GAME LOGIC METHODS
     * ============================================================================ */
    
    /**
     * @brief Handle incoming UDP data from clients.
     */
    void handleIncomingData();
    /** @brief Accept and process TCP registration packets (name handshake). */
    void handleIncomingTcp();
    
    // Platform-specific helpers to keep network code readable
protected:
    // Platform hooks implemented by derived classes
    /**
     * @brief Platform-specific UDP initialization (socket, setsockopt, bind, non-blocking).
     * @return true on success, false otherwise.
     */
    virtual bool initUdp() = 0;
    /**
     * @brief Platform-specific TCP initialization (socket, setsockopt, bind+listen, non-blocking).
     * @return true on success, false otherwise.
     */
    virtual bool initTcp() = 0;
    /**
     * @brief Accept and handle pending TCP connections (non-blocking loop).
     */
    virtual void handleIncomingTcpImpl() = 0;
    /**
     * @brief Receive and handle pending UDP datagrams (non-blocking loop).
     */
    virtual void handleIncomingDataImpl() = 0;
    /**
     * @brief Send a small text message to a client over UDP (platform implementation).
     * @param remote_ep Destination endpoint.
     * @param msg Message content to send.
     */
    virtual void sendToClientImpl(const sockaddr_in& remote_ep, const std::string& msg) = 0;
    /**
     * @brief Close sockets and join threads (platform implementation).
     */
    virtual void cleanupSocketsImpl() = 0;
    
    /**
     * @brief Process an input packet from a specific client.
     * @param client_id ID of the client sending the input.
     * @param pkt Input packet structure containing player actions.
     */
    void processInputPacket(uint32_t client_id, const InputPacket& pkt);
    
    /**
     * @brief Process a text message from a client.
     * @param client_addr Socket address of the client.
     * @param message Text message content.
     */
    void processMessage(const sockaddr_in& client_addr, const std::string& message);
    
    /**
     * @brief Send a message to a specific client.
     * @param client_addr Socket address of the target client.
     * @param message Message content to send.
     */
    void sendToClient(const sockaddr_in& client_addr, const std::string& message);
    
    /**
     * @brief Broadcast a message to all clients except the sender.
     * @param sender_addr Socket address of the sender to exclude.
     * @param message Message content to broadcast.
     */
    void broadcastToOthers(const sockaddr_in& sender_addr, const std::string& message);
    
    /**
     * @brief Broadcast a message to all connected clients.
     * @param message Message content to broadcast.
     */
    void broadcastToAll(const std::string& message);

    /**
     * @brief Broadcast a message to all clients within a specific lobby.
     * @param lobbyCode Lobby identifier code.
     * @param message Message content to broadcast.
     */
    void broadcastToLobby(const std::string& lobbyCode, const std::string& message);
    
    /**
     * @brief Apply all pending inputs to their respective players.
     * @param dt Delta time for this update tick.
     */
    void integrateInputs(float dt);
    
    /**
     * @brief Clean all entitites (enemies, projectiles).
     */
    void cleanupDeadEntities();

    /**
     * @brief Update all game logic (enemies, projectiles, collisions).
     */
    void updateGameLogic();
    
    /**
     * @brief Send current game state to all clients.
     */
    void sendGameState();

    /**
     * @brief End the currently running game session and return to lobby state.
     * @param reason Short ASCII reason string (e.g., "ALL_DEAD").
     */
    void endCurrentGame(const std::string& reason);
    
    // cleanup moved to public
    
    /**
     * @brief Generate a unique key string from client address.
     * @param client_addr Socket address of the client.
     * @return String key representing the client.
     */
    std::string getClientKey(const sockaddr_in& client_addr) const;
    
    /**
     * @brief Find a client ID from their socket address.
     * @param client_addr Socket address to search for.
     * @return Client ID if found, 0 otherwise.
     */
    uint32_t findClientId(const sockaddr_in& client_addr) const;

    /**
     * @brief Indicates whether a derived server handles the game loop externally (threaded).
     * @return true if the derived implementation runs its own loop thread; false otherwise.
     */
    virtual bool hasExternalGameLoop() const { return false; }

    /**
     * @brief Platform-specific hook invoked when a game ends.
     *        Should stop the game loop thread, disable UDP handling in base loop,
     *        and restart the per-lobby UDP listener thread for the lobby.
     * @param code Lobby code that just ended.
     */
    virtual void onGameEnded(const std::string& code) = 0;

    virtual bool verifyGameEnded();

    /** @brief Shared mutex for protecting network/game state when accessed concurrently. */
    std::mutex netMutex;

    /* =========================================================================
     * CONNECTION TIMEOUT MANAGEMENT
     * ========================================================================= */
protected:
    /** @brief Record activity for a client (touch timeout). */
    void noteClientActivity(uint32_t clientId);
    /** @brief Remove a client and clean all associated state (players, endpoint bindings). */
    void removeClient(uint32_t clientId);
    /** @brief Periodically scan and disconnect inactive clients. */
    void checkClientTimeouts();
    /** @brief Count connected, non-timed-out clients in a given lobby. */
    size_t countActiveClientsInLobby(const std::string& code);
};

#ifndef _WIN32
    #include "linux/linux.server.hpp"
#else
    #include "windows/windows.server.hpp"
#endif

namespace network {
    class LinuxServer;
    class WindowsServer;
}

#ifdef _WIN32
    using Server = network::WindowsServer;
#else
    using Server = network::LinuxServer;
#endif

#endif
