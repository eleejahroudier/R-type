/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Thu, Oct, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     graphical                                                                        *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *       _|_|_|_|  _|_|_|    _|_|_|  _|_|_|_|_|  _|_|_|_|    _|_|_|  _|    _|           *
 *       _|        _|    _|    _|        _|      _|        _|        _|    _|           *
 *       _|_|_|    _|_|_|      _|        _|      _|_|_|    _|        _|_|_|_|           *
 *       _|        _|          _|        _|      _|        _|        _|    _|           *
 *       _|_|_|_|  _|        _|_|_|      _|      _|_|_|_|    _|_|_|  _|    _|           *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#pragma once

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <iostream>
#include <iomanip>
#include <cstring>
#include <map>
#include <string>

#include "../network/network.hpp"
#include "../../ecs/components/components.hpp"
#include "../../ecs/entity/registry.hpp"
#include "../../ecs/system/systems.hpp"
#include "ui/ui_controller.hpp"

namespace graphic {

    /**
     * @brief Mapping between SDL key codes and game input flags.
     *
     * Each key corresponds to a bitmask value used to represent
     * player actions (jump, movement, shooting, etc.).
     */
    const std::map<SDL_Keycode, uint8_t> inputMap = {
        {SDLK_SPACE, 0x01}, // Jump
        {SDLK_UP,    0x02}, // Forward
        {SDLK_DOWN,  0x04}, // Backward
        {SDLK_LEFT,  0x08}, // Left
        {SDLK_RIGHT, 0x10}, // Right
        {SDLK_f,     0x20}, // Shoot
        {SDLK_e,     0x40}, // Interact
        {SDLK_x,     0x80}  // Special
    };

    using UiState = ui::UiState;

    /**
     * @struct Texture
     * @brief Wrapper structure for an SDL texture with its dimensions.
     */
    struct Texture {
        SDL_Texture* tex{nullptr};
        int w{0};
        int h{0};
    };

    /**
     * @struct ParallaxLayer
     * @brief Represents a scrolling background layer with parallax effect.
     */
    struct ParallaxLayer {
        Texture texture;
        float scrollSpeed{1.0f};
        float offsetX{0.0f};
        bool enabled{true};
    };

    /**
     * @class Game
     * @brief Main graphical engine of the game.
     *
     * This class manages the game window, rendering, user input,
     * events, textures, and UI screens.
     */
    class Game {
        public:
            /* Core Methods */

            /**
             * @brief Initialize the game window, renderer, and subsystems.
             * @return 0 on success, non-zero on failure.
             */
            int init(void);

            /**
             * @brief Close the game, free resources, and quit SDL.
             * @return 1 on all cases.
             */
            int close(void);

            /**
             * @brief Initialize the audio subsystem.
             * @return true on success, false on failure.
             */
            bool initAudio(void);

            /**
             * @brief Clean up audio resources.
             */
            void closeAudio(void);

            /**
             * @brief Play the shoot sound effect.
             */
            void playShootSound(void);
            /**
             * @brief Play the enemy death sound effect.
             */
            void playEnemyDeathSound(void);
            /**
             * @brief Play the special X key sound effect.
             */
            void playXSound(void);

            /**
             * @brief Main game loop runner.
             * @param client Reference to the network client.
             */
            void run(network::Client &client);
            void setPlayerName(const std::string& name) { _playerName = name; }

            /**
             * @brief Process user input and system events.
             */
            void manage_events(void);

            /* Event handlers (split for readability) */
            /**
             * @brief Handle the lobby code event when a player join a lobby.
             * @param ev SDL Event
             */
            void handleEnterCodeEvent(const SDL_Event& ev);

            /**
             * 
             */
            void handleInGameEvent(const SDL_Event& ev);
            void handlePauseEvent(const SDL_Event& ev, bool &running);
            void handleGameOverEvent(const SDL_Event& ev, bool &running);

            /**
             * @brief Handle data received from the network.
             * @param buffer Pointer to the data buffer.
             * @param received Number of bytes received.
             */
            void manage_data(uint8_t *buffer, int received);

            /**
             * @brief Handle inputs and send them to the server.
             * @param client player's Client instance.
             */
            void get_inputs(network::Client &client);

            /**
             * @brief Render the current game frame to the window.
             */
            void render(void);

            /* Lobby & Join Code */
            void showLobbyHost(const std::string& code);
            void showLobbyGuest();
            void showEnterCode();

            /* UI methods */

            /**
             * @brief Draw the main menu screen.
             */
            void drawMainMenu();

            /**
             * @brief Draw the level selection screen.
             */
            void drawLevelSelect();

            /**
             * @brief Draw the pause menu screen.
             */
            void drawPause();
            void drawGameOver();

            /**
             * @brief Draw the in-game HUD (health, score, etc.).
             */
            void drawHud();

            /* Parallax Background */

            /**
             * @brief Initialize parallax background layers.
             * @return true on success, false on failure.
             */
            bool initParallax();

            /**
             * @brief Update parallax layer positions.
             * @param deltaTime Time elapsed since last frame.
             */
            void updateParallax(float deltaTime);

            /**
             * @brief Render all parallax background layers.
             */
            void renderParallax();

            /**
             * @brief Change parallax background to green planet theme (level 2+).
             * @param level The target level (only level 2 supported).
             */
            void changeBackgroundLevel(int level);

            /* Assets */
            /**
             * @brief Load an image texture.
             * @param path Image path.
             * @param out Not loaded texture.
             * @return Returns true if succeed, false otherwise.
             */
            bool loadTexture(const std::string& path, Texture& out);

            /**
             * @brief Unload an image texture.
             * @param t Loaded texture.
             */
            void unloadTexture(Texture& t);

            /* Sprite Rendering */
            /**
             * @brief Render all sprites.
             * @param rendered Game renderer.
             */
            void renderSprites(SDL_Renderer *renderer);

            /**
             * @brief Create a texture.
             * @param path path to the image converted in a texture.
             * @return Returns an SDL_Texture.
             */
            SDL_Texture* getTexture(const std::string& path);

            /* Text */
            /**
             * @brief Draw a text in the center of the screen.
             * @param txt The text string.
             * @param cx, cy Text coordonates.
             * @param color Text color.
             * @return Returns true if succeed, false otherwise.
             */
            bool drawTextCenter(const std::string& txt, int cx, int cy, SDL_Color color);

            /**
             * @brief Draw a text at the given screen position (top-left anchored).
             * @param txt The text string.
             * @param x, y Top-left coordinates in pixels.
             * @param color Text color.
             * @return Returns true if succeed, false otherwise.
             */
            bool drawText(const std::string& txt, int x, int y, SDL_Color color);

            /* Helpers */
            /**
             * @brief Check if all players are dead.
             * @return Returns true if they are all dead, false otherwise.
            */
            bool allPlayersDead() const;

            /**
             * @brief Print debug information for all players.
             */
            void printAllPlayersDebug();

            /* SDL Public Variables */
            SDL_Window *window = nullptr;       ///< Game SDL window.
            SDL_Renderer *renderer = nullptr;   ///< Game SDL renderer.
        private:
            /* Game Variables */
            bool _running = true;               ///< Game running boolean.
            uint16_t _timestamp = 0;            ///< Game timestamp.
            SDL_Event _event;                   ///< Game SDL event.
            uint8_t _flags = 0;                 ///< Input flag currently pressed.
            ecs::entity _registry;              ///< Entities registry.
            
            /* UI Modules */
            UiState _ui = UiState::MainMenu;    ///< UI state (menu, ingame...)
            ui::UiController _uiCtrl;           ///< UI controller.
            std::string _joinCodeInput;         ///< Temporary code input buffer
            bool _isHost{false};                ///< Whether this client is lobby creator
            std::string _lobbyCode;             ///< Current lobby code
            std::string _playerName;            ///< Player name
            network::Client* _client{nullptr};  ///< Client pointer for UI actions
            uint32_t _lobbyPingCounter{0};      ///< Throttle UDP keepalive in lobby

            /* UI Textures */
            Texture _bg;                        ///< Background texture.
            Texture _btnStart;                  ///< Start button texture.
            Texture _btnQuit;                   ///< Quit button texture.
            Texture _levelThumb;                ///< Level selection button texture.

            /* Audio System */
            Mix_Chunk* _shootSound{nullptr};    ///< Player shoot sound effect
            Mix_Chunk* _xSound{nullptr};        ///< Sound played when pressing X
            Mix_Chunk* _enemyDeathSound{nullptr}; ///< Enemy death sound effect
            Mix_Chunk* _gameOverSound{nullptr};   ///< Game over sound effect
            Mix_Music* _bgMusic{nullptr};       ///< Background music for in-game
            bool _lastShootPressed{false};      ///< Track if F key was pressed last frame
            bool _lastXPressed{false};          ///< Track if X key was pressed last frame
            bool _autoFire{false};              ///< Auto-fire toggle (C key)
            bool _lastCTogglePressed{false};    ///< Track if C key was pressed last frame
            /* Audio control */
            void playBackgroundMusic();
            void playGameOverSound();
            void stopBackgroundMusic();

            /* Parallax Layers */
            ParallaxLayer _parallaxLayers[3];   ///< Parallax layers
            int _currentBackgroundLevel{1};     ///< Current background level

            /* Sprite Textures Cache */
            std::map<std::string, SDL_Texture*> _textureCache;  ///< All textures cache

            /* Screen Size */
            int _screenW{1920};                 ///< Screen width
            int _screenH{1080};                 ///< Screen height

            /* Font */
            TTF_Font* _font{nullptr};           ///< Text font
    };
}
