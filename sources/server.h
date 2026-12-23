// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

#ifndef WEBSERVER_SERVER_H
#define WEBSERVER_SERVER_H

#include <string>
#include "../mongoose/mongoose.h"

#ifdef ENABLE_FILESYSTEM_ACCESS
# include "../ftp/ftp_event_handler.h"
#endif


#define _PRINT(mg_str) (int)mg_str.len, mg_str.buf
#define _SPRINT(stdstring) stdstring.size(), stdstring.c_str()
#define _EXPAND(mg_str) mg_str.buf, (int)mg_str.len
#define _MATCH_CSTR(str) mg_str(str), nullptr


extern std::string http_address;
extern std::string https_address;
extern std::string ftp_address;
extern std::string tls_path;
extern std::string config_dir;
extern std::string server_verification_email;
extern std::string server_verification_email_password;
extern std::string server_verification_smtp_server;
extern long log_level, hexdump;

#ifdef ENABLE_FILESYSTEM_ACCESS
extern pthread_mutex_t ftp_callback_mutex;
#endif

extern void server_init();
extern void server_run();


typedef void (*path_handler_function)(struct mg_connection* connection, struct mg_http_message* msg);

typedef struct
{
    std::string path_regex;
    std::string description;
    path_handler_function fn;
} registered_path_handler;

extern void register_path_handler(const std::string& path, const std::string& description, path_handler_function fn);

#endif //WEBSERVER_SERVER_H
