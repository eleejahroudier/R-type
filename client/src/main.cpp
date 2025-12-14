
#define SDL_MAIN_HANDLED

#include "./graphical/graphical.hpp"
#include "./network/network.hpp"

int main(int argc, char **argv) {
    graphic::Game game;
    network::Client client;

    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <port> <server_ip> <player_name>" << std::endl;
        return 84;
    }
    if (game.init())
        return game.close();
    if (client.register_client(argv[2], std::atoi(argv[1])))
        return 84;
    client.setPlayerName(argv[3]);
    game.setPlayerName(argv[3]);
    if (client.init())
        return game.close();
    game.run(client);
    client.close();
    game.close();
    return 0;
}
