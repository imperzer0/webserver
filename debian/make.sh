#!/bin/bash

set -eu

pkgname="webserver"
pkgver="3.0"
makedepends=('build-essential' 'cmake' 'make' 'gcc' 'g++' 'openssl' 'libssl-dev' 'curl' 'libcurl4-openssl-dev')

pkgdir="$(pwd)/$pkgname"
srcdir="$(pwd)/src"


# Default Parameters
DEBUG_BUILD=0
INSTALL=0
JUSTLOAD=0
UPDATES=

# Parse CL Arguments
__POSITIONAL_ARGS__=()

while [[ $# -gt 0 ]]; do
  case $1 in
    -d)
      DEBUG_BUILD=1
      shift # past argument
      ;;
    -i)
      INSTALL=1
      shift # past argument
      ;;
    -l)
      JUSTLOAD=1
      shift # past argument
      ;;
    -u)
      UPDATES="--yes"
      shift # past argument
      ;;
    -*)
      echo "Unknown option $1"
      echo ""
      echo "Available options:"
      echo "-d  : Build as Debug"
      echo "-u  : Yes to updates"
      echo "-i  : Install"
      echo "-l  : Load the functions only"
      echo "      Meant to be used like this: \`source $0 -l\`."
      echo "      It will bring DEB_... functions into the current shell for you to execute manually."
      exit 1
      ;;
    *)
      __POSITIONAL_ARGS__+=("$1") # save positional arg
      shift # past argument
      ;;
  esac
done

set -- "${__POSITIONAL_ARGS__[@]}" # restore positional parameters



function DEB_update_upgrade() {
  echo "-> DEB_update_upgrade()"



  sudo apt-get update || exit 11;
  sudo apt-get upgrade "${UPDATES}" || exit 11;
}

function DEB_install_deps() {
  echo "-> DEB_install_deps($pkgname)"

  # shellcheck disable=SC2048
  for package in ${makedepends[*]}; do
    if [[ "$(dpkg-query -W -f='${db:Status-Status}\n')" != "installed" ]]; then
      sudo apt-get install --yes "$package" >/dev/null && echo "Installed \"$package\"" || exit 10;
      sudo apt-mark auto "$package"
    fi
  done
}

function DEB_init_dirs() {
  echo "-> DEB_init_dirs($pkgname) in $(pwd)"

  rm -rfv "$srcdir" && echo "Removed old source directory" || exit 1;
  rm -rfv "$pkgdir" && echo "Removed old package directory" || exit 1;
  mkdir -pv "$srcdir";
  mkdir -pv "$pkgdir";

  cd "$srcdir" || exit 1;
}

function DEB_copy_files() {
  _srcprefix="../.."
  echo "-> DEB_copy_files($pkgname:$_srcprefix->$srcdir) in $(pwd)"

  cp -rfv "$_srcprefix/CMakeLists.txt" "$srcdir/.";

  cp -rfv "$_srcprefix/sources/" "$srcdir/.";
  cp -rfv "$_srcprefix/resources/" "$srcdir/.";
  cp -rfv "$_srcprefix/ftp/" "$srcdir/.";
  cp -rfv "$_srcprefix/mongoose/" "$srcdir/.";
  cp -rfv "$_srcprefix/strscan/" "$srcdir/.";



  source=()
  sha512sums=()

  source=(${source[*]} "resources/favicon.ico")
  sha512sums=(${sha512sums[*]} "72850225ffda45dff7f87645e80512ddce302fec175df7adb0e6d8d91f5f5a2131250fe91510b35f19cf05c1d229aa9eb8f71594c918555acb0418f3c2975cff")

  source=(${source[*]} "resources/CascadiaMono.woff")
  sha512sums=(${sha512sums[*]} "180d3248b16d5d3ed3aca598eb67e7edb8ec8553c21edafe96d9d268989c0d7896a615c7e67527d1fca913308e1b24a363a59c7826b7e341012e853736db4fa6")

  for i in ${!source[*]}; do
    echo -n "Checking sha512sum: ";
    echo "${sha512sums[i]} $srcdir/${source[i]}" | sha512sum --check || exit 2;
  done
}

function DEB_prepare() {
  echo "-> DEB_prepare($pkgname) in $(pwd)"

  _cwd="$(pwd)"

  cd "ftp/debian" || exit 3;

  echo " >> Executing makepkg.sh in [$(pwd)]..."
  bash "make.sh" && echo "Success" || exit 3;

  sudo dpkg --unpack "fineftp-server.deb" || exit 3;
  sudo apt-get install --yes --fix-broken || exit 3;

  sudo apt-mark auto fineftp-server

  cd "$_cwd" || exit 3;
}

function DEB_build() {
  echo "-> DEB_build($pkgname\[v$pkgver]) in $(pwd)"

  _package_version=" ($pkgver)"
  _BUILD_TYPE=Release
  if [ $DEBUG_BUILD -eq 1 ]; then
    _BUILD_TYPE=Debug
  fi
  cmake -DCMAKE_BUILD_TYPE="$_BUILD_TYPE" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
    -DPACKAGE_VERSION="$_package_version" -DAPPNAME="$pkgname" . || exit 4;
  make -j 8 || exit 5;
}

function DEB_package() {
  echo "-> DEB_package($pkgname) in $(pwd)"

  rm -rfv "${pkgdir:?}/usr/bin/$pkgname" || exit 6;
  install -Dm755 "$srcdir/$pkgname" "${pkgdir:?}/usr/bin/$pkgname" || exit 6;
}

function DEB_create_control_file() {
  mkdir -p "$pkgdir/DEBIAN"
  cat <<EOF > "$pkgdir/DEBIAN/control"
Package: $pkgname
Version: $pkgver
Essential: no
Priority: optional
Maintainer: imperzer0 <dmytroperets@gmail.com>
Architecture: $(dpkg --print-architecture)
Depends: gcc, g++, openssl, libssl-dev, curl, libcurl4-openssl-dev, fineftp-server
Description: Lightweight web server with ftp support
EOF
}

function DEB_dpkg_build() {
  echo "-> DEB_dpkg_build($pkgname) in $(pwd)"

  cd ..
  dpkg-deb --verbose --root-owner-group --build "./$pkgname" || exit 8;
}


if [ $JUSTLOAD -eq 0 ]; then
  DEB_update_upgrade;
  DEB_install_deps;
  DEB_init_dirs;
  DEB_copy_files;
  DEB_prepare;
  DEB_build;
  DEB_package;
  DEB_create_control_file;
  DEB_dpkg_build;
else
  export -f DEB_update_upgrade;
  export -f DEB_install_deps;
  export -f DEB_init_dirs;
  export -f DEB_copy_files;
  export -f DEB_prepare;
  export -f DEB_build;
  export -f DEB_package;
  export -f DEB_create_control_file;
  export -f DEB_dpkg_build;
  set +eu
fi


if [ $INSTALL -eq 1 ]; then
  echo "[Finishing up] Installing package {./$pkgname.deb}..."
  sudo dpkg -i "./$pkgname.deb" || exit 200;
fi