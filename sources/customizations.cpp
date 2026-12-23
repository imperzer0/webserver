// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

#include <list>
#include <filesystem>
#include <utility>
#include "server.h"
#include "customizations.h"
#include "../resources.hpp"
#include "tools.h"
#include "users.h"

#ifdef ENABLE_FILESYSTEM_ACCESS
#include "../ftp/ftp_user.h"
#include "../ftp/ftp_event_handler.h"
#endif

//
// TODO: You can add email hostnames to one of these lists to filter out undesired email hosts
// Note: If you leave a list empty it will have no effect
//

// Allow only these mail servers
std::set<std::string> server_verification_email_hosts_whitelist{
    // Add hostnames here as comma separated list of strings: "str1", "str2", "str3" ... "strn"
};

// Block these mail servers
std::set<std::string> server_verification_email_hosts_blacklist{
    // Add hostnames here as comma separated list of strings: "str1", "str2", "str3" ... "strn"
};

void file_stats_dashboard();

/// Register user-defined web path and ftp handlers
void register_additional_handlers()
{
    // TODO: You can create your own handlers over here
    // There is a working example down below.
    // And here are templates for your convenience.
    //
    // For http paths:
    // register_path_handler(
    //     "PATH", "DESCRIPTION",
    //     [](struct mg_connection* connection, struct mg_http_message* msg)
    //     {
    //         // **Your code Here**
    //     }
    // );
    //

    // For ftp:
    // You can inject code into 3 predefined spots:
    //   on_send
    //   on_receive
    //   on_process
    //
    // ftp_injected<on_..._fn>::$().add([](arguments...)
    //     {
    //         // **Your code Here**
    //     }
    // );

    file_stats_dashboard();
}


#ifdef ENABLE_FILESYSTEM_ACCESS
typedef struct
{
    unsigned long total_users, total_files;
    std::set<std::string> online_users;
} dashboard_data;

static dashboard_data statistics = {.total_users = 0, .total_files = 0, .online_users = { }};

#endif


unsigned long count_all_files(std::string path)
{
    static unsigned long last_result = 0;
    static uint64_t last_scan = 0;
    if (mg_now() - last_scan <= 5'000) // Every 5 seconds
        return last_result;

    unsigned long count = 0;
    for (std::filesystem::recursive_directory_iterator it(path);
         it != std::filesystem::recursive_directory_iterator{ }; ++it)
        if (it->is_regular_file())
            ++count;

    last_result = count;
    last_scan = mg_now();
    return count;
}

void file_stats_dashboard()
{
#ifdef ENABLE_FILESYSTEM_ACCESS

    // Here is an example of a dashboard
    register_path_handler(
        "/dashboard", "View Dashboard",
        [](struct mg_connection* connection, struct mg_http_message* msg)
        {
            statistics.total_files = count_all_files(getcwd());
            statistics.total_users = get_registered_users()->size();

            mg_http_reply(
                connection, 200, "", RESOURCE(dashboard_html),
                statistics.online_users.size(), statistics.total_users, statistics.total_files
            );
        }
    );

    ftp_injected<on_process_fn>::$().add([](
            const std::string& ftp_command, const std::string& parameters, const std::string& ftp_working_directory,
            const std::string& username, std::shared_ptr<::fineftp::FtpUser> ftp_user
        )
        {
            if (ftp_command == "USER")
                statistics.online_users.insert(username);
            else if (ftp_command == "QUIT")
                statistics.online_users.erase(username);
        });
#endif
}
