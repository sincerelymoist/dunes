#!/bin/bash
# Run once, on your Dunes PC, in this folder: makes the key that signs Dunes updates.
#   keys/dunes-archive-key.asc        public  - commit it; every Dunes PC trusts this key
#   ~/dunes-signing-key-PRIVATE.asc   private - paste into GitHub as the DUNES_SIGNING_KEY secret,
#                                               then keep a copy somewhere safe (a USB stick) and
#                                               delete it from the PC. Never commit it.
set -e
cd "$(dirname "$0")"
if [ -s keys/dunes-archive-key.asc ]; then
  echo "keys/dunes-archive-key.asc already exists - you only need one key. Stopping."; exit 1
fi
export GNUPGHOME="$(mktemp -d)"
gpg --batch --pinentry-mode loopback --passphrase '' \
    --quick-gen-key "Dunes Linux Updates <updates@dunes-linux.invalid>" ed25519 sign 0 2>/dev/null
mkdir -p keys
gpg --armor --export > keys/dunes-archive-key.asc
umask 077
gpg --armor --pinentry-mode loopback --passphrase '' --export-secret-keys > ~/dunes-signing-key-PRIVATE.asc
rm -rf "$GNUPGHOME"
echo
echo "Done."
echo "  Public key:  keys/dunes-archive-key.asc (commit this)"
echo "  Private key: ~/dunes-signing-key-PRIVATE.asc"
echo
echo "Next: open the file below, copy ALL of it, and paste it into GitHub:"
echo "  your repo > Settings > Secrets and variables > Actions > New repository secret"
echo "  Name: DUNES_SIGNING_KEY"
echo
echo "  xdg-open ~/dunes-signing-key-PRIVATE.asc"
