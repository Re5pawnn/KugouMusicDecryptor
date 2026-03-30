# Kugou Music Decryptor

Desktop tool for decrypting Kugou encrypted audio files.

Supported input formats:

- `.kgm`
- `.kgma`
- `.kgg` (requires `KGMusicV3.db`)

## Repository Layout

- `kugoutest/`: C++ decrypt core (CLI)
- `KugouDecryptor.UI/`: WinForms desktop UI
- `installer/KugouDecryptorSetup.iss`: Inno Setup installer script
- `build_release.ps1`: one-command build + package script

## Build Installer

From the project root:

```powershell
.\build_release.ps1 -Version 1.0.1
```

Output installer:

`dist\KugouMusicDecryptor_Setup_1.0.1.exe`

## How To Use

1. Launch `Kugou Music Decryptor`.
2. Add or drag-drop `.kgm/.kgma/.kgg` files.
3. Select output folder.
4. If `.kgg` files are included, set `KGMusicV3.db` path (or click Auto Detect).
5. Click `Start Decrypt`.

Decrypted files are copied to the selected output folder.
