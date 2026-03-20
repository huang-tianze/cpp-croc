#ifndef _COMM_COMM_H_
#define _COMM_COMM_H_

#include <asio.hpp>

namespace comm {
namespace fs = std::filesystem;
using asio::ip::tcp;
using asio::ip::udp;

struct CommInfo {
    bool isCompress_;
    enum class HOST_TYPE : unsigned short {
        SENDER,
        RECEIVER,
        SERVER
    } hostType_;
    std::size_t fileSize_;
    std::string roomName_;
    std::string filePath_;
};

class Serializer {
  public:
    static std::vector<std::byte> serialize(const CommInfo &info) {
        std::vector<std::byte> buf;

        auto append = [&](auto &&v) {
            auto *p = reinterpret_cast<const std::byte *>(&v);
            buf.insert(buf.end(), p, p + sizeof(v));
        };

        append(info.isCompress_);
        append(info.hostType_);
        append(info.fileSize_);

        append_string(buf, info.roomName_);
        append_string(buf, info.filePath_);

        return buf;
    }

    static CommInfo deserialize(const std::vector<std::byte> &buf) {
        CommInfo info{};
        size_t offset = 0;

        auto read = [&](auto &v) {
            std::memcpy(&v, buf.data() + offset, sizeof(v));
            offset += sizeof(v);
        };

        read(info.isCompress_);
        read(info.hostType_);
        read(info.fileSize_);

        info.roomName_ = read_string(buf, offset);
        info.filePath_ = read_string(buf, offset);

        return info;
    }

  private:
    static void append_string(std::vector<std::byte> &buf,
                              const std::string &s) {
        uint32_t len = s.size();
        auto *p = reinterpret_cast<const std::byte *>(&len);
        buf.insert(buf.end(), p, p + sizeof(len));
        buf.insert(buf.end(), reinterpret_cast<const std::byte *>(s.data()),
                   reinterpret_cast<const std::byte *>(s.data()) + len);
    }

    static std::string read_string(const std::vector<std::byte> &buf,
                                   size_t &offset) {
        uint32_t len{};
        std::memcpy(&len, buf.data() + offset, sizeof(len));
        offset += sizeof(len);

        std::string s(reinterpret_cast<const char *>(buf.data() + offset), len);
        offset += len;
        return s;
    }
};

enum class REQUEST_TYPE : uint8_t {
    INIT_SENDER,
    INIT_RECVER,
    FILE_REQUEST,
    FILE_DATA,
    DONE,
    ERROR,
};

class Comm {
  public:
    explicit Comm(asio::io_context &io) : socket_(io) {}

    tcp::socket &socket() { return socket_; }

    void connect(std::string_view ip, uint16_t port) {
        tcp::endpoint ep(asio::ip::make_address(ip), port);
        socket_.connect(ep);
    }

    void send_packet(std::span<const std::byte> data) {
        uint32_t len = static_cast<uint32_t>(data.size());

        std::array<asio::const_buffer, 2> buffers{
            asio::buffer(&len, sizeof(len)),
            asio::buffer(data.data(), data.size())};

        asio::write(socket_, buffers);
    }

    std::vector<std::byte> recv_packet() {
        uint32_t len{};
        asio::read(socket_, asio::buffer(&len, sizeof(len)));

        std::vector<std::byte> buffer(len);
        asio::read(socket_, asio::buffer(buffer));

        return buffer;
    }

    void send_raw(std::span<const std::byte> data) {
        asio::write(socket_, asio::buffer(data));
    }

    size_t recv_raw(std::span<std::byte> buffer) {
        std::error_code ec;
        size_t n = socket_.read_some(asio::buffer(buffer), ec);

        if (ec == asio::error::eof)
            return 0;

        if (ec)
            throw asio::system_error(ec);

        return n;
    }

  private:
    tcp::socket socket_;
};

} // namespace comm
#endif
