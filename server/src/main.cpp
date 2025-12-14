/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Wed, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     main                                                                             *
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

#include "network/server.hpp"
#include <iostream>
#include <csignal>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
#endif

static volatile bool running = true;

#ifndef _WIN32
void signalHandler(int signal)
{
    std::cout << "\nSignal reçu (" << signal << "), arrêt du serveur..." << std::endl;
    running = false;
}
#else
BOOL WINAPI consoleHandler(DWORD signal) {
    switch (signal) {
        case CTRL_C_EVENT:
        case CTRL_CLOSE_EVENT:
        case CTRL_LOGOFF_EVENT:
        case CTRL_SHUTDOWN_EVENT:
            std::cout << "\nSignal reçu, arrêt du serveur..." << std::endl;
            running = false;
            return TRUE;
        default:
            return FALSE;
    }
}
#endif

int main(void)
{
    std::cout << "=== R-TYPE SERVER ===" << std::endl;
    std::cout << "Démarrage du serveur..." << std::endl;

#ifndef _WIN32
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
#else
    if (!SetConsoleCtrlHandler(consoleHandler, TRUE)) {
        std::cerr << "Erreur configuration gestionnaire de signaux" << std::endl;
        return 84;
    }
#endif

    Server server;

    if (!server.initialize()) {
        std::cerr << "Erreur initialisation serveur" << std::endl;
        server.cleanup();
        return 84;
    }

    std::cout << "Serveur en fonctionnement. Appuyez sur Ctrl+C pour arrêter." << std::endl;

    try {
            server.run();
#ifdef _WIN32
            Sleep(1);
#else
            usleep(1000);
#endif
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 84;
    } catch (...) {
        std::cerr << "Exception inconnue" << std::endl;
        return 84;
    }

    std::cout << "[INFO] Boucle principale terminée, nettoyage..." << std::endl;
    server.cleanup();
    std::cout << "Serveur arrêté proprement." << std::endl;
    return 0;
}
