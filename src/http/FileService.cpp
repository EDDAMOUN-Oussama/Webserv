#include "http/FileService.hpp"

namespace ws {
bool FileService::readFile(const std::string &path, std::string &body) const
{
    // HASSAN TODO: implement binary-safe reading; report errors to handler.
    (void)path;
    body.clear();
    return false;
}
} // namespace ws
