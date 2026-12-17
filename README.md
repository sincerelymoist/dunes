# Dunes Linux

Update server for **Dunes Linux**, a calm, familiar desktop built on Ubuntu 26.04 and GNOME.

Every Dunes PC that's connected gets new versions from here in **System Preferences › Software
Update**. Each update is one cumulative package, `dunes-update`, in the `pool` folder; GitHub signs
it and publishes it at **https://sincerelymoist.github.io/dunes/**.

## Connect a Dunes PC (once per PC)

In Terminal:

```
curl -fsSL https://sincerelymoist.github.io/dunes/setup-this-pc.sh | sudo bash
```

## One-time setup of this repository

1. **Turn on GitHub Pages:** Settings › Pages › *Build and deployment* › Source: **GitHub Actions**.
2. **Make the signing key, on your Dunes PC** (signing proves an update really comes from you). In
   Terminal:

   ```
   mkdir -p ~/dunes-key && cd ~/dunes-key
   curl -fsSLO https://raw.githubusercontent.com/sincerelymoist/dunes/main/make-key.sh
   bash make-key.sh
   ```

   It makes two files:
   - `~/dunes-key/keys/dunes-archive-key.asc`, the **public** key. It goes in this repository's
     `keys` folder.
   - `~/dunes-signing-key-PRIVATE.asc`, the **private** key. Copy all of it into
     **Settings › Secrets and variables › Actions › New repository secret**, named
     `DUNES_SIGNING_KEY`. Then keep a copy somewhere safe (a USB stick) and delete it from the PC.
     **Never upload the private key into the repository, or anywhere else.**
3. When the public key is in `keys/`, the **Actions** tab runs *Publish updates*; once it's green,
   connect your PC with the command above.

## Publishing an update

Add the new `dunes-update_….deb` to `pool/` (remove the older one) and push. The workflow builds
the package list, signs it and publishes it in about a minute.
