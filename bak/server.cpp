#include <asio.hpp>
#include <iostream>
#include <unordered_map>

using asio::ip::tcp;

struct Peer {
    std::string ip;
    int port;
};

std::unordered_map<std::string, tcp::socket *> clients;

int main() {
    asio::io_context io;
    tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 9000));

    std::cout << "Signaling server started on 9000...\n";

    while (true) {
        auto socket = new tcp::socket(io);
        acceptor.accept(*socket);

        std::thread([socket]() {
            try {
                char data[1024];
                size_t len = socket->read_some(asio::buffer(data));
                std::string name(data, len);

                std::cout << "Client: " << name << " connected\n";

                clients[name] = socket;

                // 如果已有两个客户端，就互相通知
                if (clients.size() >= 2) {
                    auto it = clients.begin();
                    auto name1 = it->first;
                    auto sock1 = it->second;
                    ++it;
                    auto name2 = it->first;
                    auto sock2 = it->second;

                    auto ep1 = sock1->remote_endpoint();
                    auto ep2 = sock2->remote_endpoint();

                    std::string msg1 =
                        ep2.address().to_string() + ":" + std::to_string(10000);
                    std::string msg2 =
                        ep1.address().to_string() + ":" + std::to_string(10000);

                    asio::write(*sock1, asio::buffer(msg1));
                    asio::write(*sock2, asio::buffer(msg2));
                }

            } catch (...) {
                std::cout << "Client disconnected\n";
            }
        }).detach();
    }

    io.run();
}
