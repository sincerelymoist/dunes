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
2. **Set up the signing key, on your Dunes PC** (signing proves an update really comes from you).
   In Terminal:

   ```
   curl -fsSLO https://raw.githubusercontent.com/sincerelymoist/dunes/main/setup-signing.sh
   bash setup-signing.sh
   ```

   It signs in to GitHub, makes the key, puts the private half straight into the
   `DUNES_SIGNING_KEY` secret and uploads the public half to `keys/`. No copying or pasting.
   A private backup stays in `~/.dunes-signing-key-BACKUP.asc`. **Never paste the private key
   anywhere.**
3. When the public key is in `keys/`, the **Actions** tab runs *Publish updates*; once it's green,
   connect your PC with the command above.

## Publishing an update

Add the new `dunes-update_….deb` to `pool/` and push. Keep the two updates before it there
too (remove anything older): that's what lets a Dunes PC go back to the previous update from
Software Update (or `sudo dunes-revert` in Terminal) if a new one causes trouble. The workflow builds
the package list, signs it and publishes it in about a minute.
