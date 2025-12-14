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

bool graphic::Game::initAudio(void)
{

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "SDL_mixer could not initialize! SDL_mixer Error: " << Mix_GetError() << std::endl;
        return false;
    }


    const std::string shootSoundPath = "client/assets/sound_effects/player_shoot/alien-ray-gun-90345.mp3";
    _shootSound = Mix_LoadWAV(shootSoundPath.c_str());
    if (!_shootSound) {
        std::cerr << "Failed to load shoot sound effect from '" << shootSoundPath << "': " << Mix_GetError() << std::endl;
        return false;
    }

    const std::string xSoundPath = "client/assets/sound_effects/player_shoot/player_shot_3.mp3";
    _xSound = Mix_LoadWAV(xSoundPath.c_str());
    if (!_xSound) {
        std::cerr << "Warning: failed to load X key sound from '" << xSoundPath << "': " << Mix_GetError() << std::endl;

    }


    const std::string enemyDeathPath = "client/assets/sound_effects/enemy_death_3.mp3";
    _enemyDeathSound = Mix_LoadWAV(enemyDeathPath.c_str());
    if (!_enemyDeathSound) {
        std::cerr << "Warning: failed to load enemy death sound from '" << enemyDeathPath << "': " << Mix_GetError() << std::endl;
    }


    const std::string gameOverPath = "client/assets/sound_effects/game_original_sound/8-bit-game-over-sound-effect-331435.mp3";
    _gameOverSound = Mix_LoadWAV(gameOverPath.c_str());
    if (!_gameOverSound) {
        std::cerr << "Warning: failed to load game over sound from '" << gameOverPath << "': " << Mix_GetError() << std::endl;
    }

    std::cout << "Audio system initialized successfully!" << std::endl;
    return true;
}

void graphic::Game::closeAudio(void)
{

    if (_shootSound) {
        Mix_FreeChunk(_shootSound);
        _shootSound = nullptr;
    }
    if (_xSound) {
        Mix_FreeChunk(_xSound);
        _xSound = nullptr;
    }
    if (_enemyDeathSound) {
        Mix_FreeChunk(_enemyDeathSound);
        _enemyDeathSound = nullptr;
    }
    if (_gameOverSound) {
        Mix_FreeChunk(_gameOverSound);
        _gameOverSound = nullptr;
    }


    if (_bgMusic) {
        Mix_FreeMusic(_bgMusic);
        _bgMusic = nullptr;
    }


    Mix_Quit();
}

void graphic::Game::playShootSound(void)
{
    if (_shootSound) {
        Mix_PlayChannel(-1, _shootSound, 0);
    }
}

void graphic::Game::playXSound(void)
{
    if (_xSound) {
        Mix_PlayChannel(-1, _xSound, 0);
    }
}

void graphic::Game::playEnemyDeathSound(void)
{
    if (_enemyDeathSound) {
        Mix_PlayChannel(-1, _enemyDeathSound, 0);
    }
}

void graphic::Game::playGameOverSound(void)
{
    if (_gameOverSound) {
        Mix_PlayChannel(-1, _gameOverSound, 0);
    }
}

void graphic::Game::playBackgroundMusic()
{
    if (!_bgMusic) {
        const std::string musicPath = "client/assets/sound_effects/game_original_sound/game-8-bit-short-328396.mp3";
        _bgMusic = Mix_LoadMUS(musicPath.c_str());
        if (!_bgMusic) {
            std::cerr << "Failed to load background music from '" << musicPath << "': " << Mix_GetError() << std::endl;
            return;
        }
    }

    if (Mix_PlayingMusic() == 0) {
        Mix_PlayMusic(_bgMusic, -1);
    }
}

void graphic::Game::stopBackgroundMusic()
{
    if (Mix_PlayingMusic()) {
        Mix_HaltMusic();
    }
}
