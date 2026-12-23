// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

/// This file generally should contain functions that could be used
/// in any setting, not just this project
///
/// Ex: string operations, getcwd()...

#include "tools.h"

#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <ftw.h>
#include <pthread.h>
#include <linux/limits.h>
#include <unistd.h>
#include <sys/stat.h>


//// Threads/Parallel execution ////

mutex_locker::mutex_locker(pthread_mutex_t* mutex) : mutex(mutex)
{
    if (this->mutex)
        pthread_mutex_lock(mutex);
}

mutex_locker::~mutex_locker()
{
    if (this->mutex)
        pthread_mutex_unlock(mutex);
}


//// Data Operations ////

bool starts_with(const char* str, const char* prefix)
{
    for (; *prefix; ++prefix, ++str)
        if (*prefix != *str)
            return false;
    return true;
}

std::pair<std::string, unsigned long> split_address(const std::string& ip_and_port)
{
    std::string host;
    host.reserve(4 * 4 + 6);
    int colon = 0;
    for (; colon < ip_and_port.size(); ++colon)
    {
        if (ip_and_port[colon] == ':')
            break;
        host.push_back(ip_and_port[colon]);
    }

    if (host.empty())
        host = "127.0.0.1";

    ++colon;

    unsigned long port = std::stoul(ip_and_port.substr(colon));

    return {std::move(host), port};
}


//// Path/FS ////

std::string getcwd()
{
    char cwd[PATH_MAX]{ };
    if (getcwd(cwd, PATH_MAX) == nullptr)
        return "";
    cwd[PATH_MAX - 1] = 0;
    return std::string(cwd);
}

std::string realpath(const std::string& path)
{
    char rp[PATH_MAX]{ };
    if (realpath(path.c_str(), rp) == nullptr)
        return "";
    rp[PATH_MAX - 1] = 0;
    return std::string(rp);
}


bool rm_rf(const std::string& path)
{
    struct stat st{ };
    if (stat(path.c_str(), &st) < 0)
        return true;
    return nftw(path.c_str(), [](const char* fpath, const struct stat*, int, struct FTW*) -> int
    {
        int rv = remove(fpath);
        if (rv) perror(fpath);
        return rv;
    }, 64, FTW_DEPTH | FTW_PHYS) == 0;
}


bool mkdir_p(const std::string& path)
{
    if (path.empty())
        return false;

    // Check if exists
    struct stat st{ };
    if (stat(path.c_str(), &st) == 0)
    {
        // Directory - success
        if (S_ISDIR(st.st_mode))
            return true;
        // Anything else - failure
        return false;
    }

    // Dirty path copy
    char tmp[PATH_MAX]{ };

    // Is the path too long?
    if (path.size() >= PATH_MAX)
        return false;

    memcpy(tmp, path.c_str(), path.size());
    size_t len = path.size();

    // Remove trailing slashes
    while (tmp[len - 1] == '/')
        tmp[--len] = 0;

    // Always say that the root ("/") directory exists
    if (len == 1 && tmp[0] == '/')
        return true;

    for (char* p = tmp + 1; *p; p++)
        if (*p == '/')
        {
            // Cut it here
            *p = 0;

            if (stat(tmp, &st) == 0)
            {
                // Exists but is not a directory
                if (!S_ISDIR(st.st_mode))
                    return false;
            }
            else if (mkdir(tmp, S_IRWXU) != 0 && errno != EEXIST) // Not actually redundant. Racing condition remedy.
                return false;

            // Restore
            *p = '/';
        }

    // Successful dir creation
    if (mkdir(tmp, S_IRWXU) == 0) return true;
    // An error other than: "Already Exists"
    if (errno != EEXIST) return false;
    // Check if it's a directory
    return stat(tmp, &st) == 0 && S_ISDIR(st.st_mode); // Can be false if another thread manages to create that direcory over
}


static bool is_under_canon_root(const std::string& target, const char* canon_root, size_t canon_root_size = -1)
{
    if (canon_root_size == -1)
        canon_root_size = std::strlen(canon_root);

    if (canon_root_size == 1 && canon_root[0] == '/')
        return true;

    if (std::strncmp(target.c_str(), canon_root, canon_root_size) != 0)
        return false;

    return target[canon_root_size] == '\0' || target[canon_root_size] == '/';
}

std::string resolve_under_root(const std::string& path, const std::string& root, resolve_status* status)
{
    auto set_status = [&](const resolve_status s)
    {
        if (status) *status = s;
        return std::string{ };
    };

    // Invalid state: empty root
    if (root.empty())
        return set_status(resolve_status::invalid);

    char canon_root[PATH_MAX];
    // Try resolving root
    if (realpath(root.c_str(), canon_root) == nullptr)
        return set_status(resolve_status::invalid);

    if (path.empty())
    {
        if (status) *status = resolve_status::ok;
        return root;
    }

    // Not a valid linux path separator - has nothing to do in the path
    if (path.find('\\') != std::string::npos ||
        path.find('\0') != std::string::npos)
        return set_status(resolve_status::invalid);

    auto rel = path.c_str();

    // Try relative path
    while (*rel == '/')
        ++rel;

    // Try appending relative path to root:  root/rel
    char candidate[PATH_MAX];
    int n = snprintf(candidate, sizeof(candidate), "%s/%s", canon_root, rel);
    if (n < 0 || n >= sizeof(candidate))
        return set_status(resolve_status::invalid);

    // Try resolving our candidate:  path/rel
    char canon_target[PATH_MAX];
    if (realpath(candidate, canon_target) != nullptr) // path exists
    {
        std::string resolved(canon_target);
        if (!is_under_canon_root(resolved, canon_root))
            return set_status(resolve_status::outside_root);

        if (status) *status = resolve_status::ok;
        return std::move(resolved);
    }

    // Target does not exist (or an intermediate component is missing / broken symlink).
    // Check whether the deepest existing ancestor is inside canon_root.

    // If it's something more serious - invalidate
    if (errno != ENOENT && errno != ENOTDIR)
        return set_status(resolve_status::invalid);

    std::string probe(candidate);
    struct stat lst{ };
    while (true)
    {
        // If the leaf itself is a dangling symlink, lstat succeeds -> still a 404/invalid target inside/outside root
        if (::lstat(probe.c_str(), &lst) == 0 && S_ISLNK(lst.st_mode))
        {
            char link_canon[PATH_MAX];
            if (::realpath(probe.c_str(), link_canon) == nullptr && errno == ELOOP)
                return set_status(resolve_status::outside_root);
        }

        // If we reached the bottom leaf
        const auto slash = probe.find_last_of('/');
        if (slash == std::string::npos || slash == 0)
            return set_status(resolve_status::outside_root);

        probe.erase(slash);
        // If it was supposed to be under our root
        if (probe == canon_root)
            return set_status(resolve_status::not_found); // but, still, does not exist

        char canon_ancestor[PATH_MAX];
        // Try resolving the ancestor. What if it exists?
        if (::realpath(probe.c_str(), canon_ancestor) != nullptr)
        {
            if (!is_under_canon_root(canon_ancestor, canon_root))
                return set_status(resolve_status::outside_root);

            return set_status(resolve_status::not_found);
        }
    }
}


std::string path_dirname(const std::string& path)
{
    if (path.empty())
        return "";
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? "" : path.substr(0, slash);
}


std::string path_basename(std::string path)
{
    if (path.empty())
        return "";
    while (path.ends_with('/'))
        path.pop_back();
    if (path.empty())
        return "";
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

std::string FILE_read_all(const std::string& file)
{
    FILE* f = fopen(file.c_str(), "rb");
    if (!f) return "";

    if (fseek(f, 0, SEEK_END))
    {
        fclose(f);
        return "";
    }

    const long len = ftell(f);
    if (len < 0)
    {
        fclose(f);
        return "";
    }

    rewind(f);

    std::string buf(len, 0);

    size_t total_read = 0;
    while (total_read < buf.size())
    {
        const size_t n = fread(buf.data() + total_read, 1, buf.size() - total_read, f);
        if (n == 0)
            break;

        total_read += n;
    }

    const bool ok = ferror(f) == 0 && total_read == buf.size();
    fclose(f);

    return ok ? buf : "";
}
