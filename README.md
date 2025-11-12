# General DLL Injector

A Windows GUI application for injecting DLLs into running processes with support for saving and loading injection presets.

## Features

- **Process Selection**: Browse and select from all running processes with their PIDs
- **DLL Injection**: Inject DLLs using CreateRemoteThread method
- **Preset Management**: Save and load injection configurations for quick reuse
- **Auto-Inject**: Automatically inject on startup when a preset is selected
- **User-Friendly GUI**: Clean Windows interface built with Win32 API

## Requirements

- Windows 10 or later
- Administrator privileges (required for injecting into most processes)
- Visual Studio 2019 or later (for building from source)

## Building

1. Open `General injector.sln` in Visual Studio
2. Select your target configuration (Debug/Release) and platform (x86/x64)
3. Build the solution (Ctrl+Shift+B)
4. The executable will be in the `Debug` or `Release` folder

## Usage

### Basic Injection

1. Launch the injector (run as Administrator for best results)
2. The application will display a list of all running processes
3. Click "Refresh Processes" to update the list if needed
4. Select a target process from the list
5. Enter the DLL path or filename:
   - Full path: `C:\path\to\your\library.dll`
   - Or just the filename if the DLL is in the same directory as the injector: `library.dll`
6. Click "Browse..." to select a DLL file using a file dialog
7. Click "Inject DLL" to perform the injection

### Saving Presets

1. Select a target process from the list
2. Enter or browse to the DLL you want to inject
3. Click "Save Preset"
4. The preset will be saved with a name combining the process and DLL names
5. Presets are stored in `injector_config.ini` in the same directory as the executable

### Loading Presets

1. Select a preset from the "Saved Presets" list
2. Click "Load Preset"
3. The DLL path will be loaded into the text field
4. If the target process is currently running, it will be auto-selected
5. Click "Inject DLL" to perform the injection

### Auto-Inject on Startup

1. Check the "Auto-inject on startup" checkbox
2. Load or save a preset
3. When you restart the injector, it will automatically:
   - Scan for the target process
   - Inject the DLL if the process is found

### Deleting Presets

1. Select a preset from the "Saved Presets" list
2. Click "Delete Preset"
3. The preset will be removed from both the list and the config file

## Configuration File

Presets are saved in `injector_config.ini` in INI format:

```ini
[notepad.exe + mydll.dll]
ProcessName=notepad.exe
DllName=mydll.dll

[chrome.exe + hook.dll]
ProcessName=chrome.exe
DllName=hook.dll
```

You can manually edit this file to add or modify presets.

## Important Notes

- **Administrator Rights**: Most processes require administrator privileges to inject into
- **DLL Architecture**: Ensure your DLL matches the target process architecture (32-bit vs 64-bit)
- **DLL Location**: If using just a filename, the DLL must be in the same directory as the injector
- **Process Security**: Some protected processes (e.g., system processes) cannot be injected into
- **Antivirus**: Some antivirus software may flag DLL injectors as suspicious

## Technical Details

The injector uses the following Windows API functions:
- `CreateToolhelp32Snapshot` - Enumerate running processes
- `OpenProcess` - Open handle to target process
- `VirtualAllocEx` - Allocate memory in target process
- `WriteProcessMemory` - Write DLL path to target process memory
- `CreateRemoteThread` - Execute LoadLibraryW in target process
- `LoadLibraryW` - Load the DLL into the target process

## Security Considerations

This tool is intended for legitimate purposes such as:
- Software development and debugging
- Modding games (single-player only)
- Testing and security research

**Do not use this tool for:**
- Cheating in online games
- Bypassing software protection
- Any malicious or illegal activities

## Troubleshooting

**"Failed to inject DLL"**
- Ensure you're running as Administrator
- Check that the DLL path is correct
- Verify the DLL architecture matches the target process
- Some processes have protection that prevents injection

**"Failed to find process"**
- Click "Refresh Processes" to update the list
- The process may have terminated
- Check the spelling of the process name in your preset

**"DLL file not found"**
- Verify the full path to the DLL is correct
- If using a filename only, ensure the DLL is in the same directory as the injector

## License

This project is provided as-is for educational and development purposes.