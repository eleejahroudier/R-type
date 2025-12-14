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

/**
 * @file graphical.cpp
 * @brief Main graphical module file - Functions are now distributed across:
 * 
 * - graphical_init.cpp      : Initialization and cleanup (init, close, run)
 * - graphical_render.cpp    : Rendering functions (render, drawMainMenu, drawLevelSelect, etc.)
 * - graphical_input.cpp     : Input handling (manage_events, get_inputs, manage_data)
 * - graphical_audio.cpp     : Audio system (initAudio, closeAudio, playShootSound)
 * - graphical_background.cpp: Parallax background (initParallax, updateParallax, renderParallax)
 * - graphical_utils.cpp     : Utility functions (loadTexture, drawText, getTexture, etc.)
 */

#include "graphical.hpp"

