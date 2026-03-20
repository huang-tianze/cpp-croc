#include "CLI/CLI.hpp"

#include "client.hpp"
#include "server.hpp"

#include <condition_variable>
#include <filesystem>
#include <mutex>

namespace fs = std::filesystem;

int main(int argc, char **argv) {
    CLI::App app("app desc");
    // sc = sub command

    // subcommand send
    {
        auto sc_send = app.add_subcommand("send", "send file");

        fs::path file_path;
        std::string server_ip;
        uint16_t server_port;

        sc_send->add_option("file_path", file_path, "path of file to send");
        sc_send->add_flag("--addr", server_ip);
        sc_send->add_flag("--port", server_port);

        sc_send->callback([&]() {
            client::Client client(server_ip, server_port);
            client.send_file(file_path);
        });
    }

    // subcommand server
    {
        auto sc_server = app.add_subcommand("server", "create a server");

        sc_server->callback([]() {
            server::Server s(8888);

            std::mutex m;
            std::condition_variable cv;
            std::unique_lock<std::mutex> lock(m);
            cv.wait(lock);
        });
    }
    // subcommand recv
    {
        auto sc_recv = app.add_subcommand("recv", "recv file");

        // std::string file_path;
        std::string server_ip;
        uint16_t server_port;
        std::string room_name;

        sc_recv->add_option("room_name", room_name);
        sc_recv->add_flag("--addr", server_ip);
        sc_recv->add_flag("--port", server_port);
        // sc_recv->add_flag("--room", room_name)->required();

        sc_recv->callback([&]() {
            client::Client c(server_ip, server_port);

            c.recv_file(room_name);
        });
    }

    app.require_subcommand(1);

    CLI11_PARSE(app, argc, argv);
}
