# Windows installation

1. Extract every file in the AjavMFX Windows package.
2. Close your DAW. Run **AjavMFXInstaller.exe**.
3. Choose Yes to install, select the exact 64-bit VST2 directory used by your DAW, and confirm an overwrite if updating.
4. Add the selected path to your DAW's VST2 scan folders if necessary, then rescan. Insert AjavMFX on a stereo track or bus.
5. For a manual installation, copy AjavMFX.dll to the same directory.

Uninstall: run the installer, choose No, and pick the folder containing AjavMFX.dll. Only that filename is removed after confirmation. No registry entries or DAW settings are changed. The default suggested folder is your per-user LocalAppData VSTPlugins directory; it might not be scanned by your DAW until added.

The installer and DLL are unsigned. Windows may show a publisher warning. Verify the GitHub artifact, and do not disable security settings. A 4-input VST2 host is needed for external stereo sidechain routing. Ordinary stereo processing works without a sidechain in compatible hosts.

For scripted setup in a known folder:
```
AjavMFXInstaller.exe --install-dir "C:\VSTPlugins"
AjavMFXInstaller.exe --remove-dir "C:\VSTPlugins"
```
Close host instances before updating. The installer needs permission to write in the chosen directory; it does not self-elevate.
