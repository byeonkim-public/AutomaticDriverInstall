# AMD Driver Folder Dropper

A Windows application that automates the execution of AMD Cleanup Utility.

## Features

- Drag and drop interface for selecting driver folders
- Automatically searches for AMDCleanupUtility.exe in the dropped folder
- Saves the folder path to `folder_path.txt`
- Automatically runs AMDCleanupUtility.exe and handles popup dialogs:
  - Clicks "No" on the first popup window
  - Waits for completion screen "The AMD Cleanup Utility has successfully completed."
  - Presses Enter key on the completion screen
  - Clicks "Yes" on the final popup window

## Building the Application

The application has been compiled and is ready to use. The executable is located at:
```
D:\develop\ai_dev\build\Release\AMDDriverFolderDropper.exe
```

### To rebuild from source:

1. Navigate to the project directory:
   ```
   cd D:\develop\ai_dev
   ```

2. Create and navigate to build directory:
   ```
   mkdir build
   cd build
   ```

3. Generate build files:
   ```
   cmake .. -G "Visual Studio 17 2022" -A x64
   ```

4. Build the project:
   ```
   cmake --build . --config Release
   ```

## Usage

1. Run `AMDDriverFolderDropper.exe`
2. A window will appear with the message "Drag driver folder here"
3. Drag and drop the folder containing AMD drivers into the window
4. The application will:
   - Save the folder path to `folder_path.txt`
   - Search for `AMDCleanupUtility.exe` in the folder (recursively)
   - Run the utility and automatically handle the popup dialogs

## Requirements

- Windows 10 or later
- Visual Studio 2022 (for building from source)
- CMake 3.15 or later (for building from source)

## Technical Details

- Written in C++ using Windows API
- Uses drag-and-drop functionality for folder selection
- Implements UI automation to interact with AMDCleanupUtility dialogs
- Recursively searches directories for the cleanup utility
