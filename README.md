# HexorCloudRedirect

HexorCloudRedirect adds per-game Steam Cloud saves for non-Steam-owned games. It supports Steam AutoCloud and can use local storage or sync through a configured provider. Steam Cloud remains available for normally owned games.

**Experimental software:** cloud-save changes can cause conflicts or data loss. Keep separate backups of saves you care about before enabling sync.

## Features

- Per-game cloud-save redirection, including AutoCloud support.
- Google Drive, OneDrive, Cloudflare R2, S3-compatible storage, local storage, and custom folders.
- Windows deployment app for setup, provider sign-in, managed game selection, backups, migration, and sync status.
- Linux desktop app with SLSsteam deployment, provider setup, backups, migration, app management, and optional achievement/playtime sync.
- Windows and Linux command-line tools for cloud storage and migration operations.

## Windows

Download `HexorCloudRedirect.dll` and `HexorCloudRedirect.exe` from [Releases](https://github.com/HexorTeam/HexorCloudRedirect/releases). Run the app, open **Setup**, and follow the deployment status. Choose a provider in **Cloud Provider**, complete sign-in or credentials setup, then configure the games to sync. Restart Steam after deployment.

## Linux
- Hexor Version
Download `HexorCloudRedirect-linux-x64.tar.gz` from [Releases](https://github.com/HexorTeam/HexorCloudRedirect/releases), extract it, and run the included `HexorCloudRedirect` app. The archive contains the desktop app, the Steam library, and its command-line helper. (Need HexorSteamTools to works)

- SLSsteam Version.
Install and configure SLSsteam and h3adcr-b first. Open the app’s **Setup** page, check the prerequisite status, then deploy HexorCloudRedirect. Enable cloud support in the SLSsteam configuration before using it. Select and configure a provider in **Cloud Provider**, choose the managed apps, then restart Steam.

The Linux hook must match the bitness of the Steam client. The release hook is built for 32-bit Steam. Flatpak Steam is not supported by the HexorCloudRedirect installer.

## Cloud providers

- **Google Drive** and **OneDrive** — sign in through the app.
- **Cloudflare R2** and **S3-compatible storage** — configure credentials and test the connection.
- **Local storage** — keep saves on the device without remote sync.
- **Custom folder** — sync to a chosen local or mounted folder.

Use **Migration** to move existing saves between configured providers. Use **Backups** to inspect and restore available backups. Restore operations can replace current save data; review the target before confirming.

## Releases

Releases include Windows app/library assets and Linux x64 app, hook, and CLI assets. SHA-256 files accompany downloadable binaries for integrity checks.

## Links

- [HexorCLI](https://github.com/HexorTeam/HexorCLI)
- [HexorCloudRedirect releases](https://github.com/HexorTeam/HexorCloudRedirect/releases)

## Reference & Credits
- [https://github.com/OpenSteam001/OpenSteamTool](https://github.com/OpenSteam001/OpenSteamTool)
- [https://github.com/crghofficial/cloudredirect](https://github.com/crghofficial/cloudredirect)
- [https://github.com/madoiscool/LuaTools](https://github.com/madoiscool/LuaTools)
- [https://github.com/madoiscool/BetterSteamTools](https://github.com/madoiscool/BetterSteamTools)
- [https://github.com/madoiscool/CloudRedirect](https://github.com/madoiscool/CloudRedirect)
- [https://github.com/AceSLS/SLSsteam](https://github.com/AceSLS/SLSsteam)
- [https://github.com/SteamAutoCracks/Steam-auto-crack](https://github.com/SteamAutoCracks/Steam-auto-crack)
