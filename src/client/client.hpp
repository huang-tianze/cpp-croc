#ifndef _CLIENT_H_
#define _CLIENT_H_

#include "comm.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace client {
using asio::ip::tcp;
using comm::Comm;
using comm::CommInfo;
using comm::Serializer;
namespace fs = std::filesystem;

class Client {
  public:
    Client(std::string ip, uint16_t port)
        : serverIp_(std::move(ip)), serverPort_(port) {}

    void send_file(const fs::path &path) {
        asio::io_context io;

        Comm conn(io);
        conn.connect(serverIp_, serverPort_);

        CommInfo info{};
        info.hostType_ = CommInfo::HOST_TYPE::SENDER;
        info.filePath_ = path;
        info.fileSize_ = fs::file_size(path);

        conn.send_packet(Serializer::serialize(info));

        auto resp = Serializer::deserialize(conn.recv_packet());

        std::cout << "Room: " << resp.roomName_ << "\n";

        auto ready = Serializer::deserialize(conn.recv_packet());
        if (ready.hostType_ != CommInfo::HOST_TYPE::SERVER ||
            ready.roomName_ != resp.roomName_) {
            throw std::runtime_error("invalid ready signal from server");
        }

        std::cout << "Receiver ready, start sending...\n";

        std::ifstream file(path, std::ios::binary);
        std::vector<std::byte> buf(static_cast<size_t>(64 * 1024));

        while (file) {
            file.read(reinterpret_cast<char *>(buf.data()),
                      static_cast<std::streamsize>(buf.size()));
            auto n = file.gcount();
            if (n > 0)
                conn.send_raw(std::span(buf.data(), static_cast<size_t>(n)));
        }

        try {
            conn.socket().shutdown(tcp::socket::shutdown_send);
        } catch (const std::exception &) {
        }
    }

    void recv_file(const std::string &room) {
        asio::io_context io;

        Comm conn(io);
        conn.connect(serverIp_, serverPort_);

        CommInfo info{};
        info.hostType_ = CommInfo::HOST_TYPE::RECEIVER;
        info.roomName_ = room;

        conn.send_packet(Serializer::serialize(info));

        std::ofstream file("recv.bin", std::ios::binary);

        std::vector<std::byte> buf(static_cast<size_t>(64 * 1024));

        while (true) {
            size_t n = conn.recv_raw(buf);
            if (n == 0)
                break;

            file.write(reinterpret_cast<char *>(buf.data()),
                       static_cast<std::streamsize>(n));
        }
    }

  private:
    std::string serverIp_;
    uint16_t serverPort_;
};
} // namespace client
#endif
