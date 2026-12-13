# Mac setup

1. Go to https://developer.spotify.com/dashboard and create an app. Under Redirect URIs add exactly `http://127.0.0.1:8888/callback` (use the IP, `localhost` is not allowed). Save, then copy the Client ID and Client Secret from the app settings.

2. Get the refresh token. In Terminal, from this `mac/` folder:

   ```
   export SPOTIFY_CLIENT_ID=your_client_id
   export SPOTIFY_CLIENT_SECRET=your_client_secret
   python3 spotify_token.py
   ```

   Approve in the browser. The script prints the refresh token once and doesn't save it, so copy it straight away.

3. Open `firmware/include/secrets.h` (copy it from `secrets.example.h` if it isn't there) and paste in the client id, client secret and refresh token. That file is gitignored, keep it that way.

4. Install the ping script:

   ```
   mkdir -p ~/.deskdash
   cp deskdash-ping.sh ~/.deskdash/
   chmod +x ~/.deskdash/deskdash-ping.sh
   ```

5. Add the hooks to `~/.claude/settings.json`. If the file already has a `"hooks"` key, don't replace it. Add the `UserPromptSubmit` and `Stop` entries from `hooks.json` into the existing arrays. If there's no `"hooks"` key yet, paste the whole thing in as a top-level key. Restart Claude Code (or open `/hooks` once) so it picks them up.

6. Test it with the board on and on the same Wi-Fi:

   ```
   ~/.deskdash/deskdash-ping.sh prompt
   ```

   The buddy should go "cooking". Then `~/.deskdash/deskdash-ping.sh stop` should settle it again.

If `deskdash.local` doesn't resolve, set `DESKDASH_HOST` to the board's IP, e.g. `export DESKDASH_HOST=192.168.1.50` in your shell profile. The hook runs in Claude Code's environment, so it needs to be set where Claude Code launches from.
