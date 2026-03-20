#ifndef _PROTOCOL_HPP_
#define _PROTOCOL_HPP_

#include <cstddef>
#include <filesystem>
namespace fs = std::filesystem;

class Protocol {
  public:
    explicit Protocol(fs::path &path) noexcept : path(path) {
        file_size = fs::file_size(path);
        file_name = path.filename();
    }

    std::size_t get_file_size() const noexcept { return file_size; }

    std::string get_file_name() const noexcept { return file_name; }

  private:
    fs::path path;
    std::size_t file_size;
    std::string file_name;
};

#endif
