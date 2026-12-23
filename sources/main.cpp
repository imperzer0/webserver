// Copyright (c) 2022-2026 Perets Dmytro
// Author: Perets Dmytro <dmytroperets@gmail.com>

#include "constants.h"
#include "server.h"
#include <getopt.h>


static constexpr const char* short_args = "t:l:m:M:s:Hvh";
static constexpr struct option long_args[] = {
    { "http_address",   required_argument, nullptr, 10 },
    { "http-address",   required_argument, nullptr, 10 },
    { "https_address",  required_argument, nullptr, 11 },
    { "https-address",  required_argument, nullptr, 11 },
    { "ftp_address",    required_argument, nullptr, 12 },
    { "ftp-address",    required_argument, nullptr, 12 },
    { "configs",        required_argument, nullptr, 'c' },
    { "tls",            required_argument, nullptr, 't' },
    { "loglevel",       required_argument, nullptr, 'l' },
    { "email",          required_argument, nullptr, 'm' },
    { "email-password", required_argument, nullptr, 'M' },
    { "smtp-server",    required_argument, nullptr, 's' },
    { "hexdump",        no_argument,       nullptr, 'H' },
    { "version",        no_argument,       nullptr, 'v' },
    { "help",           no_argument,       nullptr, 'h' },
    { nullptr, 0,                          nullptr, 0 }
};


static void help()
{
    ::printf(APPNAME " v" VERSION "\n");
    ::printf("Usage: " APPNAME " [OPTIONS]...\n");
    ::printf("Runs http(s) server.\n");
    ::printf("Options:\n");
    ::printf("   --http-address  <ip address>  Address for http connections. Default: %s\n", http_address.c_str());
    ::printf("   --https-address <ip address>  Address for https connections. Default: %s\n", https_address.c_str());
    ::printf("   --ftp-address   <ip address>  Address for ftp connections. Default: %s\n", ftp_address.c_str());
    ::printf("   --configs         | -c  <directory>   Directory with server configuration files. Default: %s\n", config_dir.c_str());
    ::printf("*  --tls             | -t  <path>        Path to ssl keypair directory. If not specified - no tls.\n");
    ::printf("   --loglevel        | -l  <level>       Set log level (from 0 to 4). Default: %ld\n", log_level);
    ::printf("   --email           | -m  <email>       Send a verification link to a newly registered user from this email.\n");
    ::printf("   --email-password  | -M  <password>    Password for your email account (auth token).\n");
    ::printf("   --smtp-server     | -s  <ip address>  SMTP server api address.\n");
    ::printf("   --hexdump         | -H                Enable hex dump.\n");
    ::printf("   --version         | -v                Show version information.\n");
    ::printf("   --help            | -h                Show this help message.\n\n");
    ::puts(" * Required with '--https_address'.\n\n");
    ::puts(" In order to generate ssl certificates in current folder run following bash commands:\n\n");
    ::puts(" CASUBJ=\"/C=UA/ST=Ukraine/L=Zakarpattia/O=imperzer0/CN=CAwebserver\";\n");
    ::puts(" CRTSUBJ=\"/C=UA/ST=Ukraine/L=Zakarpattia/O=imperzer0/CN=CRTwebserver\";\n");
    ::puts(" ##  This is just an example. You can and should change the values above\n");
    ::puts(" # Generate CA (Certificate Authority)\n");
    ::puts(" openssl genrsa -out ca.key 2048;\n");
    ::puts(" openssl req -new -x509 -days 365 -key ca.key -out ca.pem -subj $CASUBJ;\n");
    ::puts(" # Generate server certificate\n");
    ::puts(" openssl genrsa -out key.pem 2048;\n");
    ::puts(" openssl req -new -key key.pem -out csr.pem -subj $CRTSUBJ;\n");
    ::puts(" openssl x509 -req -days 365 -in csr.pem -CA ca.pem -CAkey ca.key -set_serial 01 -out cert.pem;\n");

    ::exit(34);
}

int main(int argc, char** argv)
{
    int option_index, option;
    while ((option = ::getopt_long(argc, argv, short_args, long_args, &option_index)) > 0)
    {
        switch (option)
        {
            case 10:
            {
                http_address = optarg;
                break;
            }
            case 11:
            {
                https_address = optarg;
                break;
            }
            case 12:
            {
                ftp_address = optarg;
                break;
            }
            case 'c':
            {
                config_dir = optarg;
                break;
            }
            case 't':
            {
                tls_path = optarg;
                break;
            }
            case 'l':
            {
                log_level = ::strtol(optarg, nullptr, 10);
                break;
            }
            case 'm':
            {
                server_verification_email = optarg;
                break;
            }
            case 'M':
            {
                server_verification_email_password = optarg;
                break;
            }
            case 's':
            {
                server_verification_smtp_server = optarg;
                break;
            }
            case 'H':
            {
                hexdump = 1;
                break;
            }
            case 'v':
            {
                ::printf(APPNAME "version: " VERSION "\n");
                help();
                break;
            }
            case 'h':
            default: help();
        }
    }

    server_init();
    server_run();

    return 0;
}
