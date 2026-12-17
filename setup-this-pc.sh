#!/bin/bash
# Connects this Dunes PC to the Dunes update repository, once. After this, new Dunes
# updates show up in System Preferences › Software Update like any other update.
#   curl -fsSL __REPO_URL__setup-this-pc.sh | sudo bash
set -e
URL="__REPO_URL__"
if [ "$(id -u)" != 0 ]; then
  echo "Please run it with sudo:  curl -fsSL ${URL}setup-this-pc.sh | sudo bash"; exit 1
fi
tmp="$(mktemp)"
curl -fsSL "${URL}keys/dunes-archive-key.asc" -o "$tmp"
gpg --dearmor < "$tmp" > /usr/share/keyrings/dunes-archive-keyring.gpg.new
mv /usr/share/keyrings/dunes-archive-keyring.gpg.new /usr/share/keyrings/dunes-archive-keyring.gpg
chmod 644 /usr/share/keyrings/dunes-archive-keyring.gpg
rm -f "$tmp"
cat > /etc/apt/sources.list.d/dunes.sources <<S
# Dunes Linux updates
Types: deb
URIs: ${URL}
Suites: ./
Signed-By: /usr/share/keyrings/dunes-archive-keyring.gpg
S
apt-get update -o Dir::Etc::sourcelist=/etc/apt/sources.list.d/dunes.sources \
  -o Dir::Etc::sourceparts=- -o APT::Get::List-Cleanup=0 >/dev/null
echo "Done - this PC now gets Dunes updates from ${URL}"
echo "Open System Preferences › Software Update to check now."
