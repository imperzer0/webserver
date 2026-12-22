// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

#include <list>
#include <filesystem>
#include <utility>
#include "server.h"
#include "customizations.h"
#include "../resources.hpp"
#include "tools.h"

#ifdef ENABLE_FILESYSTEM_ACCESS
#include "../ftp/ftp_user.h"
#include "../ftp/ftp_event_handler.h"
#endif

//
// TODO: You can add email hostnames to one of these lists to filter out undesired email hosts
// Note: If you leave a list empty it will have no effect
//

std::set<std::string> server_verification_email_hosts_whitelist{
    // Add hostnames here as comma separated list of strings: "str1", "str2", "str3" ... "strn"
};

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
    //   on_receive_fn
    //   on_process_fn
    //   on_send_fn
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
    unsigned long long recent_uploads_count;
    std::list<std::pair<std::string, std::string>> recent_uploaded_files;
} dashboard_data;

static dashboard_data statistics = {.recent_uploads_count = 0, .recent_uploaded_files = { }};


// Registers a function for delayed execution.
// .schedule() - registers it
// .() - executes it
// Works only with on_process_fn function type
class scheduled_handler
{
public:
    scheduled_handler(
            on_process_fn fn, std::string ftp_command, std::string parameters,
            std::string ftp_working_directory, std::shared_ptr<::fineftp::FtpUser> ftp_user
        ) :
        handler(fn), ftp_command(std::move(ftp_command)), parameters(std::move(parameters)),
        ftp_working_directory(std::move(ftp_working_directory)), ftp_user(std::move(ftp_user)) { }

    scheduled_handler() = default;

    void schedule(
            on_process_fn handler, std::string ftp_command, std::string parameters,
            std::string ftp_working_directory, std::shared_ptr<::fineftp::FtpUser> ftp_user
        )
    {
        if (handler == nullptr)
        {
            this->handler = handler;
            this->ftp_command = std::move(ftp_command);
            this->parameters = std::move(parameters);
            this->ftp_working_directory = std::move(ftp_working_directory);
            this->ftp_user = std::move(ftp_user);
        }
    }

    static scheduled_handler& $() { return *_this; }

    void operator()()
    {
        if (this->handler == nullptr) return;

        this->handler(ftp_command, parameters, ftp_working_directory, ftp_user);
        this->handler = nullptr;
    }

private:
    static scheduled_handler* _this;

    on_process_fn handler = nullptr;
    std::string ftp_command;
    std::string parameters;
    std::string ftp_working_directory;
    std::shared_ptr<::fineftp::FtpUser> ftp_user;
};

scheduled_handler* scheduled_handler::_this = new scheduled_handler();

#endif


void file_stats_dashboard()
{
#ifdef ENABLE_FILESYSTEM_ACCESS
    // Here is an example of a dashboard that counts uploaded files
    register_path_handler(
        "/dashboard", "View statistics on dashboard",
        [](struct mg_connection* connection, struct mg_http_message* msg)
        {
            std::string appendix;
            for (auto& f : statistics.recent_uploaded_files)
            {
                appendix += "<li><a href=\"/dir/" + f.second + "\">" + f.first + "</a></li>\n";
                MG_INFO(("Indexed '%s' => '%s'.", f.first.c_str(), f.second.c_str()));
            }

            mg_http_reply(
                connection, 200, "", RESOURCE(dashboard_html),
                statistics.recent_uploads_count, appendix.c_str()
            );
        }
    );

    ftp_injected<on_process_fn>::$().add([](
            const std::string& ftp_command, const std::string& parameters, const std::string& ftp_working_directory,
            std::shared_ptr<::fineftp::FtpUser> ftp_user
        )
        {
            scheduled_handler::$()(); // Execute previously registered function

            if (ftp_command == "STOR")
            {
                // Register for execution next time
                scheduled_handler::$().schedule(
                    [](
                        const std::string& ftp_command, const std::string& parameters,
                        const std::string& ftp_working_directory,
                        std::shared_ptr<::fineftp::FtpUser> ftp_user
                    )
                    {
                        std::string filepath;
                        if (!parameters.empty() && (parameters[0] == '/'))
                            filepath = parameters;
                        else
                            filepath = ftp_working_directory + "/" + parameters;

                        std::string local_root_path = ftp_user->local_root_path_;
                        while (local_root_path.ends_with('/')) local_root_path.pop_back();
                        filepath = local_root_path + "/" + filepath;

                        struct stat st{ };
                        if (::stat(filepath.c_str(), &st) == 0 && S_ISREG(st.st_mode))
                        {
                            ++statistics.recent_uploads_count;

                            filepath.erase(filepath.size() - 5); // remove .part additional extension
                            std::filesystem::path base(getcwd());
                            std::filesystem::path fpath(filepath);
                            statistics.recent_uploaded_files.emplace_front(path_basename(filepath), std::filesystem::relative(fpath, base).string());
                            while (statistics.recent_uploaded_files.size() > MAX_RECENT_UPLOAD_RECORDS_COUNT)
                                statistics.recent_uploaded_files.pop_back();
                        }
                    }, ftp_command, parameters, ftp_working_directory, std::move(ftp_user)
                );
            }
        });
#endif
}
