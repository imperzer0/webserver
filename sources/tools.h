// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

#ifndef WEBSERVER_TOOLS_H
#define WEBSERVER_TOOLS_H

#include <string>

// Locks the scope it's initialized in
class mutex_locker
{
    pthread_mutex_t* mutex;

public:
    explicit mutex_locker(pthread_mutex_t* mutex);

    ~mutex_locker();

    mutex_locker(const mutex_locker&) = delete;
    mutex_locker& operator=(const mutex_locker&) = delete;
    mutex_locker(mutex_locker&&) = delete;
    mutex_locker& operator=(mutex_locker&&) = delete;
};


// Calculates the length of the string during compilation (if applicable)
//  * Keep here - it needs to be accessible directly - without linking
static consteval size_t static_strlen(const char* str)
{
    size_t len = 0;
    for (; *str; ++len, ++str);
    return len;
}


/// Returns true if str starts with prefix
extern bool starts_with(const char* str, const char* prefix);

/// Splits ip:port string into a pair of <string, port_t>
extern std::pair<std::string, unsigned long> split_address(const std::string& ip_and_port);

/// Get Current Working Directory
extern std::string getcwd();

/// Resolve Absolute Path
extern std::string realpath(const std::string& path);

/// rm -rf
extern bool rm_rf(const std::string& path);

/// mkdir -p
extern bool mkdir_p(const std::string& path);

/// Exit status of resolve_under_root()
enum class resolve_status
{
    ok,           // Exists and is strictly inside (or equal to) canon_root
    not_found,    // Contained under canon_root, but target does not exist (404)
    outside_root, // Escapes root or resolves outside canon_root (403)
    invalid       // Bad input / NUL / backslash / root resolution failure (400/500)
};
/// Sandboxing. Invalidates paths outsize of root
extern std::string resolve_under_root(const std::string& path, const std::string& root, resolve_status* status = nullptr);

/// Get parent directory name of entry at given path
extern std::string path_dirname(const std::string& path);

/// Get entry base name
extern std::string path_basename(std::string path);

/// Read the contents of a file into a buffer string
extern std::string FILE_read_all(const std::string& file);


#endif //WEBSERVER_TOOLS_H
