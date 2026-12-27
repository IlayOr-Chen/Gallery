# Gallery

[![Build & Check](https://github.com/IlayOr-Chen/Gallery/actions/workflows/build.yml/badge.svg)](https://github.com/IlayOr-Chen/Gallery/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

## Overview

Gallery is a Windows desktop application written in C++ for managing users, photo albums, pictures, and user tags with persistent SQLite storage. It uses the Windows API for external image viewer process management, file attribute manipulation, and safe file operations, and integrates Python modules for photo-mosaic generation and an optional Tkinter desktop GUI.

## Screenshots & Demo

### Tkinter Desktop GUI (`Gallery/gallery_gui.py`)

![Gallery Manager GUI](docs/screenshots/gallery-gui.jpg)

### Photo-Mosaic Generator (`Gallery/mosaic.py`)

| Original Image | Generated Photo-Mosaic |
| :---: | :---: |
| ![Original Image](docs/screenshots/mosaic-original.jpg) | ![Generated Mosaic](docs/screenshots/mosaic-result.jpg) |

## Technical Architecture

The application follows a layered architecture separating CLI/command handling, domain entities, and persistence behind an abstract interface:

- **Entry Point (`Gallery/Gallery.cpp`)**: Initializes the data access layer (`DatabaseAccess`), prints runtime metadata, and dispatches numeric user commands to `AlbumManager`.
- **Application / Command Layer (`Gallery/AlbumManager.*`, `Gallery/Constants.h`)**: Maps command IDs to handler methods, manages the currently open album state, handles WinAPI process/file operations, and invokes external Python tooling.
- **Data Access Layer (`Gallery/IDataAccess.h`, `Gallery/DatabaseAccess.*`, `Gallery/MemoryAccess.*`)**: `IDataAccess` defines the persistence contract. `DatabaseAccess` implements it on top of embedded SQLite3 (`Gallery.VC.db`), while `MemoryAccess` provides an in-memory implementation.
- **Domain Entities (`Gallery/User.*`, `Gallery/Album.*`, `Gallery/Picture.*`)**: Represent database records and relationships.
- **Database Schema (`Gallery.VC.db`)**:
  - `USERS (ID, NAME)`
  - `ALBUMS (ID, NAME, CREATION_DATE, USER_ID)`
  - `PICTURES (ID, NAME, LOCATION, CREATION_DATE, ALBUM_ID)`
  - `TAGS (ID, PICTURE_ID, USER_ID)`
- **Python Extensions**:
  - `Gallery/mosaic.py`: Standalone Pillow-based photo-mosaic generator invoked from C++ via WinAPI `CreateProcessA`.
  - `Gallery/gallery_gui.py`: External Tkinter desktop interface that spawns `Gallery.exe` as a subprocess and communicates over `stdin`/`stdout` pipes using a background reader thread.

### Class Diagram

```mermaid
classDiagram
    direction TB

    class GalleryGUI {
        <<Python / Tkinter>>
        -process : Popen
        -reader_thread : Thread
        +_start_backend()
        +_send_lines(lines)
        +on_close()
    }

    class AlbumManager {
        -m_dataAccess : IDataAccess
        -m_openAlbum : Album
        -m_currentAlbumName : string
        -m_nextUserId : int
        -m_nextPictureId : int
        +executeCommand(cmd : CommandType)
        +printHelp()
        -showPicture()
        -changePicturePermission()
        -copyPicture()
        -createMosaic()
    }

    class IDataAccess {
        <<interface>>
        +open() bool
        +close()
        +clear()
        +createAlbum(album)
        +deleteAlbum(name, userId)
        +openAlbum(name) Album
        +addPictureToAlbumByName(album, pic)
        +tagUserInPicture(album, pic, userId)
        +createUser(user)
        +deleteUser(user)
        +getTopTaggedUser() User
        +getTopTaggedPicture() Picture
    }

    class DatabaseAccess {
        -_db : sqlite3
        +open() bool
        +close()
        -sqliteExec(sql : string) bool
    }

    class MemoryAccess {
        -m_albums : list~Album~
        -m_users : list~User~
        +open() bool
        +clear()
        -cleanUserData(user : User)
    }

    class User {
        -m_id : int
        -m_name : string
        +getId() int
        +getName() string
    }

    class Album {
        -m_ownerId : int
        -m_name : string
        -m_creationDate : string
        -m_pictures : list~Picture~
        +addPicture(pic : Picture)
        +removePicture(name : string)
        +tagUserInPicture(userId, picName)
        +untagUserInPicture(userId, picName)
    }

    class Picture {
        -m_pictureId : int
        -m_name : string
        -m_pathOnDisk : string
        -m_creationDate : string
        -m_usersTags : set~int~
        +tagUser(userId : int)
        +untagUser(userId : int)
        +getTagsCount() int
    }

    class MyException {
        <<exception>>
        #m_message : string
        +what()
    }

    class ItemNotFoundException {
        #m_id : int
        #m_name : string
        +what()
    }

    class AlbumNotOpenException {
    }

    GalleryGUI ..> AlbumManager : stdin/stdout pipes
    AlbumManager --> IDataAccess : depends on
    AlbumManager o-- Album : active album
    AlbumManager ..> MyException : throws

    IDataAccess <|.. DatabaseAccess : SQLite3
    IDataAccess <|.. MemoryAccess : in-memory
    IDataAccess ..> Album : persists
    IDataAccess ..> User : persists
    IDataAccess ..> Picture : persists

    Album *-- Picture : contains
    Album ..> User : owned by
    Picture ..> User : tagged users

    MyException <|-- ItemNotFoundException
    MyException <|-- AlbumNotOpenException
```

## Key Features / Challenges Solved

- **Persistent Relational Storage (SQLite3)**: Full CRUD operations, user statistics, and tag queries persisted across sessions, with cascading cleanup of albums, pictures, and tags on user or album deletion.
- **Safe External Viewer Launch & Signal Isolation (WinAPI)**: Launches Microsoft Paint or IrfanView via `CreateProcessA` and waits with `WaitForSingleObject`. A custom `SetConsoleCtrlHandler` intercepts `CTRL+C` while an external viewer is active to terminate only the viewer process (`TerminateProcess`) without killing the Gallery application.
- **External Modification Detection**: Compares `WIN32_FILE_ATTRIBUTE_DATA.ftLastWriteTime` before and after the viewer closes (`GetFileAttributesExA`, `CompareFileTime`) to notify the user if the image was edited.
- **File Permission & Copy Management**: Toggles the Windows `FILE_ATTRIBUTE_READONLY` flag using `GetFileAttributesA` / `SetFileAttributesA` with bitwise masking (`|` and `& ~`). Copies pictures on disk via `CopyFileA` (`CopyOf_<name>`) and commits to SQLite only after the OS copy succeeds.
- **C++ / Python Interoperability**: Runs `mosaic.py` from C++ via `CreateProcessA` and verifies its exit status (`GetExitCodeProcess`) before registering the generated mosaic image in the album. Includes a non-blocking Tkinter GUI wrapper (`gallery_gui.py`) over `stdin`/`stdout` pipes.

## Tech Stack

- **Core Backend**: C++ (MSVC / Visual Studio)
- **Database**: Embedded SQLite3 (`sqlite3.c` / `sqlite3.h`)
- **OS Integration**: WinAPI (`CreateProcessA`, `WaitForSingleObject`, `SetConsoleCtrlHandler`, `TerminateProcess`, `GetFileAttributesExA`, `GetFileAttributesA`, `SetFileAttributesA`, `CopyFileA`)
- **Scripting & GUI**: Python 3, Tkinter, Pillow (`PIL`)

## How to Run

### 1. Build the C++ Application
1. Open `Gallery/Gallery.sln` in Visual Studio (Windows).
2. Select a configuration (`Debug` or `Release`, `x64` or `x86`) and build the solution (`Ctrl+Shift+B`).
3. Run `Gallery.exe` directly for the console interface. `Gallery.VC.db` is created automatically on first run.

### 2. Optional: Python Dependencies (Mosaic & GUI)
Install the Python dependencies (Pillow) for the mosaic generator:
```bash
pip install -r requirements.txt
```

Launch the Tkinter desktop GUI (automatically locates `Gallery.exe` in standard Visual Studio output directories):
```bash
python Gallery/gallery_gui.py
```

*Note: Opening pictures with IrfanView expects it at `C:\Program Files\IrfanView\i_view64.exe` or `C:\Program Files (x86)\IrfanView\i_view32.exe`. Microsoft Paint (`mspaint.exe`) works out of the box on Windows.*
