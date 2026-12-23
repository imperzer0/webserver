// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

/// Project-wide constants. Make changes with caution!

#ifndef WEBSERVER_CONSTANTS_H
#define WEBSERVER_CONSTANTS_H


# define _STR(s) #s
# define MACRO_STR(v) _STR(v)


// The version is defined by cmake when you run a script that makes
// a debian or arch package. Otherwise - it is set to "(dev)" below.
# ifndef VERSION
#  define VERSION "(dev)"
# endif

# ifndef APPNAME
#  define APPNAME "webserver"
# endif

# ifndef DEFAULT_HTTP_SERVER_ADDRESS
#  define DEFAULT_HTTP_SERVER_ADDRESS "127.0.0.1:80" // Localhost port 80
# endif

# ifndef DEFAULT_HTTPS_SERVER_ADDRESS
#  define DEFAULT_HTTPS_SERVER_ADDRESS "127.0.0.1:443" // Localhost port 443
# endif

# ifndef DEFAULT_FTP_SERVER_ADDRESS
#  define DEFAULT_FTP_SERVER_ADDRESS "127.0.0.1:21" // Localhost port 21
# endif

# ifndef MAX_INLINE_FILE_SIZE
#  define MAX_INLINE_FILE_SIZE 16777216 // 16 MB
# endif

# ifndef DEFAULT_CONFIG_DIR
#  define DEFAULT_CONFIG_DIR "/etc/webserver/"
# endif

#endif //WEBSERVER_CONSTANTS_H
