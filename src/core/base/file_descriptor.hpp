// Core: owns a file descriptor and closes it automatically.
#pragma once

#include <expected>
#include <string>

#include "core/base/errors.hpp"

namespace helium {

class FileDescriptor {
public:
    FileDescriptor() = default;
    explicit FileDescriptor(int fd) : fd_(fd) {}
    ~FileDescriptor();

    // Not copyable.
    FileDescriptor(const FileDescriptor&) = delete;
    FileDescriptor& operator=(const FileDescriptor&) = delete;

    // Movable.
    FileDescriptor(FileDescriptor&& other) noexcept;
    FileDescriptor& operator=(FileDescriptor&& other) noexcept;

    int get() const { return fd_; }

private:
    int fd_ = -1;  // -1 means it holds nothing
};

// Opens a file. `flags` are the ones from open(2), such as O_RDONLY.
std::expected<FileDescriptor, Error> open_file(const std::string& path, int flags);

// A one-way tube: what goes into write_end comes out of read_end.
struct Pipe {
    FileDescriptor read_end;
    FileDescriptor write_end;
};

// Makes a pipe that doesn't leak into programs Helium starts.
std::expected<Pipe, Error> make_pipe();

} // namespace helium
