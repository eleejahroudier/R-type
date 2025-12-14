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
#include <algorithm>

bool graphic::Game::initParallax()
{
    auto resolveAsset = [](const std::string& rel) -> std::string {
        const char* prefixes[] = {"", "../", "../../", "../../../"};
        for (const char* p : prefixes) {
            std::string path = std::string(p) + rel;
            SDL_RWops* rw = SDL_RWFromFile(path.c_str(), "rb");
            if (rw) { SDL_RWclose(rw); return path; }
        }
        return rel;
    };

    std::string layer1Path = resolveAsset("client/assets/backgrounds/layer1.png");
    if (loadTexture(layer1Path, _parallaxLayers[0].texture)) {
        _parallaxLayers[0].scrollSpeed = 0.2f;
        _parallaxLayers[0].enabled = true;
    } else {
        std::cerr << "Warning: Could not load parallax layer 1" << std::endl;
        _parallaxLayers[0].enabled = false;
    }

    std::string layer2Path = resolveAsset("client/assets/backgrounds/layer2.png");
    if (loadTexture(layer2Path, _parallaxLayers[1].texture)) {
        _parallaxLayers[1].scrollSpeed = 0.5f;
        _parallaxLayers[1].enabled = true;
    } else {
        std::cerr << "Warning: Could not load parallax layer 2" << std::endl;
        _parallaxLayers[1].enabled = false;
    }

    std::string layer3Path = resolveAsset("client/assets/backgrounds/layer3.png");
    if (loadTexture(layer3Path, _parallaxLayers[2].texture)) {
        _parallaxLayers[2].scrollSpeed = 1.0f;
        _parallaxLayers[2].enabled = true;
    } else {
        std::cerr << "Warning: Could not load parallax layer 3" << std::endl;
        _parallaxLayers[2].enabled = false;
    }

    _currentBackgroundLevel = 1;
    return true;
}

void graphic::Game::updateParallax(float deltaTime)
{
    for (int i = 0; i < 3; ++i) {
        if (!_parallaxLayers[i].enabled) continue;
        
        _parallaxLayers[i].offsetX -= _parallaxLayers[i].scrollSpeed * deltaTime * 60.0f;
        
        if (_parallaxLayers[i].texture.tex) {
            float texWidth = static_cast<float>(_parallaxLayers[i].texture.w);
            if (_parallaxLayers[i].offsetX <= -texWidth) {
                _parallaxLayers[i].offsetX += texWidth;
            }
        }
    }
}

void graphic::Game::renderParallax()
{
    if (!renderer) return;

    for (int i = 0; i < 3; ++i) {
        if (!_parallaxLayers[i].enabled || !_parallaxLayers[i].texture.tex) 
            continue;

        SDL_Texture* tex = _parallaxLayers[i].texture.tex;
        int texW = _parallaxLayers[i].texture.w;
        int texH = _parallaxLayers[i].texture.h;
        
        float scale = static_cast<float>(_screenH) / static_cast<float>(texH);
        int scaledW = static_cast<int>(texW * scale);
        int scaledH = _screenH;

        int offsetX = static_cast<int>(_parallaxLayers[i].offsetX);

        SDL_Rect dst1 = {offsetX, 0, scaledW, scaledH};
        SDL_RenderCopy(renderer, tex, nullptr, &dst1);

        SDL_Rect dst2 = {offsetX + scaledW, 0, scaledW, scaledH};
        SDL_RenderCopy(renderer, tex, nullptr, &dst2);

        if (offsetX + scaledW * 2 < _screenW) {
            SDL_Rect dst3 = {offsetX + scaledW * 2, 0, scaledW, scaledH};
            SDL_RenderCopy(renderer, tex, nullptr, &dst3);
        }
    }
}

void graphic::Game::changeBackgroundLevel(int level)
{
    if (level == _currentBackgroundLevel) {
        return;
    }
    
    for (int i = 0; i < 3; ++i) {
        unloadTexture(_parallaxLayers[i].texture);
        _parallaxLayers[i].enabled = false;
        _parallaxLayers[i].offsetX = 0.0f;
    }

    std::string backgroundFolder;
    std::vector<std::string> layerNames = {"1", "2", "3"};
    
    switch (level) {
        case 1:
            // Level 1 etc ...
            {
                if (loadTexture("client/assets/backgrounds/layer1.png", _parallaxLayers[0].texture)) {
                    _parallaxLayers[0].scrollSpeed = 0.2f;
                    _parallaxLayers[0].enabled = true;
                }

                if (loadTexture("client/assets/backgrounds/layer2.png", _parallaxLayers[1].texture)) {
                    _parallaxLayers[1].scrollSpeed = 0.5f;
                    _parallaxLayers[1].enabled = true;
                }

                if (loadTexture("client/assets/backgrounds/layer3.png", _parallaxLayers[2].texture)) {
                    _parallaxLayers[2].scrollSpeed = 1.0f;
                    _parallaxLayers[2].enabled = true;
                }
            }
            break;
            
        case 2:
            backgroundFolder = "green_planet_sky";
            layerNames = {"green1", "green2", "green3"};
            break;
            
        case 3:
            backgroundFolder = "lvlsand";
            layerNames = {"sand_planet_sky", "sand_planet_midground", "sand_planet_foreground"};
            break;
            
        case 4:
            backgroundFolder = "lvlice";
            layerNames = {"ice_planet_sky", "ice_planet_midground", "ice_planet_foreground"};
            break;
            
        case 5:
            backgroundFolder = "lvlvolcanic";
            layerNames = {"volcanic_planet_sky", "volcanic_planet_midground", "volcanic_planet_foreground"};
            break;
            
        case 6:
            backgroundFolder = "lvlmars";
            layerNames = {"mars_planet_sky", "mars_planet_midground", "mars_planet_foreground"};
            break;
            
        case 7:
            backgroundFolder = "lvlnavy";
            layerNames = {"navy_planet_sky", "navy_planet_midground", "navy_planet_foreground"};
            break;
            
        case 8:
            backgroundFolder = "lvlnavy";
            layerNames = {"navy_planet_sky", "navy_planet_midground", "navy_planet_foreground"};
            break;
            
        default:
            std::cerr << "Warning: Invalid background level " << level << ", keeping current background" << std::endl;
            return;
    }
    
    // Load new background layers (for levels 2-8)
    if (level >= 2) {
        float scrollSpeeds[] = {0.2f, 0.5f, 1.0f};
        
        for (int i = 0; i < 3; ++i) {
            std::string layerPath = "client/assets/backgrounds/" + backgroundFolder + "/" + layerNames[i] + ".png";
            if (loadTexture(layerPath, _parallaxLayers[i].texture)) {
                _parallaxLayers[i].scrollSpeed = scrollSpeeds[i];
                _parallaxLayers[i].enabled = true;
            } else {
                std::cerr << "Warning: Could not load background layer " << layerPath << std::endl;
                _parallaxLayers[i].enabled = false;
            }
        }
    }

    _currentBackgroundLevel = level;
    std::cout << "[BACKGROUND] Changed to level " << level << " background" << std::endl;
}
