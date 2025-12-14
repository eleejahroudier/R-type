/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Thu, Oct, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     graphical                                                                        *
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

#include "graphical.hpp"
#include "../../ecs/system/blink.system.hpp"
#include <algorithm>

int graphic::Game::init(void)
{
    SDL_SetHint(SDL_HINT_TIMER_RESOLUTION, "1");
#if defined(_WIN32)
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");
#else
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) {
        std::cerr << "SDL Init Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        std::cerr << "SDL_image init error: " << IMG_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }
    if (TTF_Init() != 0) {
        std::cerr << TTF_GetError() << std::endl;
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    window = SDL_CreateWindow("R-Type",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1920, 1080, SDL_WINDOW_FULLSCREEN);
    if (!window) {
        std::cerr << "Window creation error: " << SDL_GetError() << std::endl;
        TTF_Quit(); IMG_Quit(); SDL_Quit();
        return 1;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "Renderer creation error: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        TTF_Quit();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    SDL_GetRendererOutputSize(renderer, &_screenW, &_screenH);
    auto resolveAsset = [](const std::string& rel) -> std::string {
        const char* prefixes[] = {"", "../", "../../", "../../../"};
        for (const char* p : prefixes) {
            std::string path = std::string(p) + rel;
            SDL_RWops* rw = SDL_RWFromFile(path.c_str(), "rb");
            if (rw) { SDL_RWclose(rw); return path; }
        }
        return rel;
    };

    const std::string fontPath   = resolveAsset("client/assets/airbolt/ttf/airbolt_font.ttf");
    const std::string buttonPath = resolveAsset("client/assets/blue_plate.png");
    if (!_uiCtrl.init(renderer, _screenW, _screenH, fontPath.c_str(), 48, buttonPath.c_str(), 36)) {
        std::cerr << "UI controller init failed" << std::endl;
    }
    if (!_font) {
        _font = TTF_OpenFont(fontPath.c_str(), 22);
        if (_font == nullptr) {
            std::cerr << "Failed to load HUD font: " << TTF_GetError() << std::endl;
        }
    }
    loadTexture(resolveAsset("client/assets/blue_plate.png"), _bg);
    _btnStart = _bg;
    _btnQuit = _bg;
    _levelThumb = _bg;
    
    initParallax();
    initAudio();
    _registry.onEnemyRemoved = [this](uint32_t /*id*/) {
        this->playEnemyDeathSound();
    };
    
    return 0;
}


int graphic::Game::close(void)
{
    unloadTexture(_bg);
    
    for (int i = 0; i < 3; ++i) {
        unloadTexture(_parallaxLayers[i].texture);
    }
    
    for (auto& pair : _textureCache) {
        if (pair.second)
            SDL_DestroyTexture(pair.second);
    }
    _textureCache.clear();
    if (_font) {
        TTF_CloseFont(_font);
        _font = nullptr;
    }
    _uiCtrl.shutdown();
    closeAudio();
    IMG_Quit();
    TTF_Quit();
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    SDL_Quit();
    return 84;
}



void graphic::Game::run(network::Client &client)
{
    _client = &client;
    _lobbyPingCounter = 0;
    int received = 0;
    double dt = 0.016;
    Uint64 prevTicks = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (_running) {
        const Uint64 now = SDL_GetPerformanceCounter();

        dt = (now - prevTicks) / freq;
        if (dt < 0.0)
            dt = 0.0;
        if (dt > 0.05)
            dt = 0.05;
        prevTicks = now;
        manage_events();
        get_inputs(client);
        updateParallax(static_cast<float>(dt));
        ecs::systems::updateProjectiles(_registry, static_cast<float>(dt));        
        ecs::systems::updatePlayerBlink(_registry.players, static_cast<float>(dt));
        if (_ui == UiState::InGame) {
            int maxPlayerLevel = 1;
            for (const auto& playerPair : _registry.players) {
                maxPlayerLevel = std::max(maxPlayerLevel, static_cast<int>(playerPair.second.level));
            }

            int targetBackgroundLevel = std::min(maxPlayerLevel, 8);
            if (targetBackgroundLevel > _currentBackgroundLevel) {
                changeBackgroundLevel(targetBackgroundLevel);
            }
        }
        received = client.get_data();
        if (received > 0)
            manage_data(client.getBuffer(), received);

        if (_ui == UiState::InGame && allPlayersDead()) {
            std::cout << "[DEBUG] JE SUIS MORT " << std::endl;
            _ui = UiState::GameOver;
        }

        render();
        _timestamp++;
    }
}
