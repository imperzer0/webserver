# Copyright (c) 2022 Perets Dmytro
# Author: Perets Dmytro <dmytroperets@gmail.com>

### BUILD Container ###
FROM debian AS build

RUN apt update
RUN apt upgrade -y
RUN apt install -y sudo

# Create a non-root user and give him root access
RUN useradd -mG sudo -s /bin/bash webserver
RUN echo 'webserver ALL=(ALL) NOPASSWD:ALL' >> /etc/sudoers

# Create a build directory
RUN mkdir -p /webserver/
# Copy everything
COPY . /webserver/
# Give webserver user permissions
RUN chown webserver:webserver -R /webserver/

# List what we got copied
WORKDIR /webserver/
RUN ls -alshp *

# Build archlinux package
WORKDIR /webserver/debian/
USER webserver
RUN bash make.sh -u


### APP Container ###
FROM debian AS app

RUN apt update
RUN apt upgrade -y
RUN apt install -y sudo

RUN mkdir -p /pack/
COPY --from=build /webserver/debian/src/ftp/debian/*.deb /pack/
WORKDIR /pack/
RUN ls -alshp

RUN dpkg -i *.deb || echo "Missing dependencies."
RUN apt install --fix-broken -y

COPY --from=build /webserver/debian/*.deb /pack/
WORKDIR /pack/
RUN ls -alshp

RUN dpkg -i *.deb || echo "Missing dependencies."
RUN apt install --fix-broken -y

# Non-root user
RUN [ "useradd", "-md", "/srv/webserver-home/","-s", "/bin/bash", "webserver" ]

# Init Server root
RUN [ "mkdir", "-p", "/srv/webserver/" ]
RUN [ "chown", "-R", "webserver:webserver", "/srv/webserver/" ]
RUN [ "chmod", "-R", "644", "/srv/webserver/" ]
RUN [ "chmod", "744", "/srv/webserver/" ]

EXPOSE 80    443    21
#      http  https  ftp

# FTP Passive Mode Ports
EXPOSE 51480-52480

# Create Certificates in /srv/certs/
RUN [ "mkdir", "-p", "/srv/certs/" ]
WORKDIR /srv/certs/
RUN [ "chmod", "-R", "700", "/srv/certs/" ]
RUN /bin/bash -c "echo -e \"CASUBJ=\"/C=UA/ST=Ukraine/L=Zakarpattia/O=dima/CN=CAwebserver\";\n\
                            CRTSUBJ=\"/C=UA/ST=Ukraine/L=Zakarpattia/O=dima/CN=CRTwebserver\";\n\
                            # Generate CA (Certificate Authority)\n\
                            openssl ecparam -genkey -name prime256v1 -out ca.key;\n\
                            openssl req -new -x509 -days 365 -key ca.key -out ca.pem -subj \\\$CASUBJ;\n\
                            # Generate server certificate\n\
                            openssl ecparam -genkey -name prime256v1 -out key.pem;\n\
                            openssl req -new -key key.pem -out csr.pem -subj \\\$CRTSUBJ;\n\
                            # Sign the public key\n\
                            openssl x509 -req -days 365 -in csr.pem -CA ca.pem -CAkey ca.key -set_serial 01 -out cert.pem;\"\
                  > generator.bash || exit 2;"
RUN [ "chmod", "+x", "generator.bash" ]
RUN [ "bash", "generator.bash" ]
RUN chmod -R 600 /srv/certs/*
RUN [ "chown", "-R", "webserver:webserver", "/srv/certs/" ]
# Check
RUN openssl x509 -in /srv/certs/cert.pem -text -noout && \
    openssl pkey -in /srv/certs/key.pem -check -noout

# Init Server config
RUN [ "mkdir", "-p", "/etc/webserver/" ]
RUN [ "chown", "-R", "webserver:webserver", "/etc/webserver/" ]
RUN [ "chmod", "-R", "700", "/etc/webserver/" ]

### RUN Configuration ###
USER webserver
WORKDIR /srv/webserver/

ENTRYPOINT ["/bin/webserver", "--tls", "/srv/certs/"]
CMD ["--loglevel", "4"]
