#include "CLI/CLI.hpp"
#include <asio.hpp>
#include <thread>

using asio::ip::tcp;
using asio::ip::udp;

int main(int argc, char **argv) {
    CLI::App app{"文件传输"};

    std::string server_ip;
    unsigned short server_port;
    std::string filename;

    app.add_option("server_ip", server_ip, "目标服务器ip")->required();
    app.add_option("port", server_port, "服务器端口号")->required();
    app.add_option("file", filename, "文件名称")->required();

    CLI11_PARSE(app, argc, argv);

    asio::io_context io;

    tcp::socket tcp_socket(io);
    tcp_socket.connect({asio::ip::make_address(server_ip), server_port});

    asio::write(tcp_socket, asio::buffer(filename));

    // 2️⃣ 接收对端信息
    char data[1024];
    size_t len = tcp_socket.read_some(asio::buffer(data));
    std::string peer_info(data, len);

    std::cout << "Peer info: " << peer_info << "\n";

    auto pos = peer_info.find(':');
    std::string peer_ip = peer_info.substr(0, pos);
    int peer_port = std::stoi(peer_info.substr(pos + 1));

    // 3️⃣ UDP socket（固定端口）
    udp::socket udp_socket(io, udp::endpoint(udp::v4(), 10000));

    udp::endpoint peer_endpoint(asio::ip::make_address(peer_ip), peer_port);

    // 4️⃣ 接收线程
    std::thread([&]() {
        char buf[1024];
        udp::endpoint sender;

        while (true) {
            size_t len = udp_socket.receive_from(asio::buffer(buf), sender);
            std::cout << "Received: " << std::string(buf, len) << "\n";
        }
    }).detach();

    // 5️⃣ 打洞（不断发包）
    for (int i = 0; i < 5; ++i) {
        udp_socket.send_to(asio::buffer("hole_punch"), peer_endpoint);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    std::cout << "Start chatting...\n";

    // 6️⃣ 输入发送
    while (true) {
        std::string msg;
        std::getline(std::cin, msg);
        udp_socket.send_to(asio::buffer(msg), peer_endpoint);
    }

    return 0;
}
