#ifndef WS_HTTP_FILESERVICE_HPP
#define WS_HTTP_FILESERVICE_HPP

// HASSAN owns ordinary disk file access (static pages, uploads, deletion).
// Input: validated filesystem path; output: contents/success/error.
// Avoid directory traversal and follow location rules from Oussama's config.
// Regular disk files are exempt from poll readiness requirement in subject.

#include <string>

namespace ws {
class FileService {
public:
    bool readFile(const std::string &path, std::string &body) const;
};
} // namespace ws
#endif
