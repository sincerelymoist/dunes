#!/bin/bash
# Run once, on your Dunes PC:  bash setup-signing.sh
# Makes the key that signs Dunes updates and gives it to GitHub, with no copying or pasting:
#   - the private half goes straight into the repository's DUNES_SIGNING_KEY secret
#   - the public half is uploaded to keys/dunes-archive-key.asc
#   - a backup of the private half is kept in ~/.dunes-signing-key-BACKUP.asc (only you can read it);
#     move it to a USB stick when you can. Never paste it anywhere.
# Running it again replaces the key with a new one.
set -e
REPO=sincerelymoist/dunes

if ! command -v gh >/dev/null; then
  echo "Installing GitHub's command-line tool (asks for your password)…"
  sudo apt-get install -y gh
fi
if ! gh auth status -h github.com >/dev/null 2>&1; then
  echo
  echo "Signing in to GitHub: copy the code it shows, then press Enter to open the browser."
  gh auth login -h github.com -p https -w
fi

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
export GNUPGHOME="$work/gnupg"
mkdir -m 700 "$GNUPGHOME"
gpg --batch --pinentry-mode loopback --passphrase '' \
    --quick-gen-key "Dunes Linux Updates <updates@dunes-linux.invalid>" ed25519 sign 0 2>/dev/null
gpg --armor --export > "$work/public.asc"
umask 077
gpg --armor --pinentry-mode loopback --passphrase '' --export-secret-keys > "$work/private.asc"

echo "Giving the private key to GitHub…"
gh secret set DUNES_SIGNING_KEY -R "$REPO" < "$work/private.asc"

echo "Uploading the public key…"
sha="$(gh api "repos/$REPO/contents/keys/dunes-archive-key.asc" --jq .sha 2>/dev/null || true)"
args=(-X PUT "repos/$REPO/contents/keys/dunes-archive-key.asc"
      -f message="Dunes update signing key (public)"
      -f content="$(base64 -w0 "$work/public.asc")")
[ -n "$sha" ] && args+=(-f sha="$sha")
gh api "${args[@]}" >/dev/null

cp "$work/private.asc" ~/.dunes-signing-key-BACKUP.asc
chmod 600 ~/.dunes-signing-key-BACKUP.asc
# earlier attempts' key files are no longer used
rm -rf ~/dunes-key ~/dunes-signing-key-PRIVATE.asc

echo
echo "All done. GitHub now publishes Dunes updates signed with your new key."
echo "A private backup is in ~/.dunes-signing-key-BACKUP.asc - keep it to yourself."
