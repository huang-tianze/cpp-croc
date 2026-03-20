#ifndef _SERVER_H_
#define _SERVER_H_

#include "comm.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>

namespace server {
using asio::ip::tcp;
using comm::Comm;
using comm::CommInfo;
using comm::Serializer;

struct Room {
    std::string roomName;

    std::shared_ptr<Comm> sender;
    std::shared_ptr<Comm> receiver;

    std::size_t fileSize{};
};

class Server {
  public:
    explicit Server(uint16_t port,
                    size_t threadCount = std::thread::hardware_concurrency())
        : work_guard_(asio::make_work_guard(io_)),
          acceptor_(io_, tcp::endpoint(tcp::v4(), port)) {
        if (threadCount == 0)
            threadCount = 1;

        accept();

        for (size_t i = 0; i < threadCount; ++i)
            threads_.emplace_back([this] { io_.run(); });
    }

  private:
    struct Room {
        std::shared_ptr<Comm> sender;
        std::shared_ptr<Comm> receiver;
        size_t fileSize{};
    };

    // NOLINTBEGIN
    asio::io_context io_;
    asio::executor_work_guard<asio::io_context::executor_type> work_guard_;
    tcp::acceptor acceptor_;
    std::vector<std::jthread> threads_;

    std::unordered_map<std::string, Room> rooms_;
    std::mutex mutex_;

    inline static std::atomic_int room_id = 0;

    // NOLINTEND

    void accept() {
        auto comm = std::make_shared<Comm>(io_);

        acceptor_.async_accept(comm->socket(), [this, comm](auto ec) {
            if (!ec) {
                std::thread([this, comm] { handle_control(comm); }).detach();
            }
            accept();
        });
    }

    void handle_control(const std::shared_ptr<Comm> &comm) {
        auto data = comm->recv_packet();
        auto info = Serializer::deserialize(data);

        if (info.hostType_ == CommInfo::HOST_TYPE::SENDER)
            handle_sender(comm, info);
        else
            handle_receiver(comm, info);
    }

    void handle_sender(const std::shared_ptr<Comm> &comm, CommInfo info) {
        std::string room = Gen_room();
        info.roomName_ = room;

        {
            std::scoped_lock lock(mutex_);
            rooms_[room].sender = comm;
            rooms_[room].fileSize = info.fileSize_;
        }

        comm->send_packet(Serializer::serialize(info));

        std::cout << "Sender ready room=" << room << "\n";
    }

    void handle_receiver(const std::shared_ptr<Comm> &comm,
                         const CommInfo &info) {
        std::shared_ptr<Comm> sender;
        size_t file_size{};

        {
            std::scoped_lock lock(mutex_);
            auto it = rooms_.find(info.roomName_);
            if (it == rooms_.end() || !it->second.sender) {
                try {
                    comm->socket().shutdown(tcp::socket::shutdown_both);
                } catch (const std::exception &) {
                }
                try {
                    comm->socket().close();
                } catch (const std::exception &) {
                }
                return;
            }

            it->second.receiver = comm;
            sender = it->second.sender;
            file_size = it->second.fileSize;
        }

        CommInfo ready{};
        ready.hostType_ = CommInfo::HOST_TYPE::SERVER;
        ready.roomName_ = info.roomName_;

        try {
            sender->send_packet(Serializer::serialize(ready));
        } catch (const std::exception &) {
            cleanup(info.roomName_);
            try {
                comm->socket().shutdown(tcp::socket::shutdown_both);
            } catch (const std::exception &) {
            }
            try {
                comm->socket().close();
            } catch (const std::exception &) {
            }
            return;
        }

        std::thread([this, room = info.roomName_, sender, receiver = comm,
                     file_size] {
            transfer(room, sender, receiver, file_size);
        }).detach();
    }

    void transfer(const std::string &room, const std::shared_ptr<Comm> &sender,
                  const std::shared_ptr<Comm> &receiver, size_t file_size) {
        std::vector<std::byte> buf(static_cast<std::size_t>(64 * 1024));
        size_t total = 0;

        while (total < file_size) {
            size_t left = file_size - total;
            size_t chunk = std::min(left, buf.size());

            size_t n = sender->recv_raw(std::span(buf.data(), chunk));
            if (n == 0)
                break;

            receiver->send_raw(std::span(buf.data(), n));
            total += n;
        }

        std::cout << "Transfer done: " << room << "\n";

        try {
            receiver->socket().shutdown(tcp::socket::shutdown_send);
        } catch (const std::exception &) {
        }
        try {
            receiver->socket().close();
        } catch (const std::exception &) {
        }

        cleanup(room);
    }

    static std::string Gen_room() {
        return "room_" + std::to_string(room_id++);
    }

    void cleanup(const std::string &room) {
        std::scoped_lock lock(mutex_);
        rooms_.erase(room);
    }
};
} // namespace server

#endif
