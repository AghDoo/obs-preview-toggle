# OBS Preview Toggle

[繁體中文](README.zh-TW.md)

Use **Tools → Show Preview Area** to free up space for docked panels.

- Uncheck to hide the center of the main window, including the source toolbar, and disable preview rendering.
- Check to show the area with OBS's current rendering setting. Enable the preview in OBS if needed.
- OBS remembers visibility across restarts and profiles. Restoring a hidden layout at startup disables preview rendering. Studio Mode temporarily shows the area and suspends the toggle. Leaving Studio Mode restores the layout without changing rendering.

Bind **Toggle Preview Area** under **Settings → Hotkeys**. The binding is profile-specific.

The plugin checks for a hidden area with preview rendering enabled only after startup restoration, when streaming starts, and when recording starts. Outside Studio Mode, it shows a 10-second status message and logs a warning without changing rendering. It suppresses repeats until you toggle the area or a check finds rendering disabled.

## Windows x64 prototype

This prototype targets OBS Studio 33 on Windows x64. The plugin recognizes the native preview widgets before changing the layout. If a later OBS version changes the widget structure, the plugin logs a warning and skips the layout change. Check the [繁體中文 version](README.zh-TW.md#驗收) for the manual validation steps, including the DeckLink chain.

GitHub Actions builds the plugin on a Windows runner. Download the `obs-preview-toggle-windows-x64` artifact from the workflow run, then extract the versioned ZIP inside it.

Copy the extracted `obs-preview-toggle` folder to `C:\ProgramData\obs-studio\plugins\`. For [portable OBS 33](https://obsproject.com/kb/legacy-plugin-developer-info), copy it to `<OBS folder>\plugins\`. The DLL and the `data` directory sit side by side within the plugin folder. Restart OBS after copying the files. To remove the plugin, close OBS and remove that plugin folder.

See [LICENSE](LICENSE) for licensing.
