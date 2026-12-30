#include "core/base/file_descriptor.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <utility>

helium::FileDescriptor::~FileDescriptor() {
    if (fd_ != -1) {
        ::close(fd_);
    }
}

// Takes other's number and leaves -1 behind, so only one of them closes it.
helium::FileDescriptor::FileDescriptor(FileDescriptor&& other) noexcept
    : fd_(std::exchange(other.fd_, -1)) {}

helium::FileDescriptor& helium::FileDescriptor::operator=(FileDescriptor&& other) noexcept {
    if (this != &other) {
        // Close what we already hold before taking over the new one.
        if (fd_ != -1) {
            ::close(fd_);
        }
        fd_ = std::exchange(other.fd_, -1);
    }
    return *this;
}

std::expected<helium::FileDescriptor, helium::Error> helium::open_file(const std::string& path,
                                                                       int flags) {
    // O_CLOEXEC stops the file leaking into programs Helium starts.
    const int number = ::open(path.c_str(), flags | O_CLOEXEC);
    if (number == -1) {
        return std::unexpected(errno_error("open", path));
    }
    return FileDescriptor(number);
}

std::expected<helium::Pipe, helium::Error> helium::make_pipe() {
    int ends[2];
    if (::pipe2(ends, O_CLOEXEC) == -1) {
        return std::unexpected(errno_error("create", "pipe"));
    }
    return Pipe{FileDescriptor(ends[0]), FileDescriptor(ends[1])};
}
