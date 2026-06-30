# playlist-ds

A terminal-based **Music Playlist Manager** written in C, built from scratch using fundamental data structures: a doubly-linked list, a fixed-size stack, and a Fisher-Yates shuffle algorithm.

> University project for the **Data Structures** course — Department of Informatics & Computer Science, University of the Aegean, 2026.

---

## Features

- **Doubly-linked list** playlist with O(1) head/tail insertion and pointer-based traversal
- **Play / Next / Previous** — navigate the playlist forward and backward
- **Shuffle mode** — Fisher-Yates in-place randomization on a temporary pointer array (list order is never mutated)
- **GoTo** — jump directly to any position in the playlist
- **History stack** — fixed-size LIFO stack (capacity: 15) that records every song played; oldest entry is evicted automatically when full
- **Go Back** — rewind playback to any entry in the history
- **Add / Delete songs** — append to the end or insert/remove at a specific index
- **Search** — by exact title or by artist name
- **Statistics** — most-played song, total playlist duration
- **Persistent storage** — auto-loads on startup and auto-saves on exit using a pipe-delimited text file

---

## Data Structures

| Structure | Implementation | Purpose |
|---|---|---|
| `Playlist` | Doubly-linked list | Ordered song collection with O(1) prev/next traversal |
| `HistoryStack` | Static array stack (size 15) | LIFO playback history with automatic eviction |
| Shuffle buffer | Temporary `Node**` pointer array | Fisher-Yates shuffle without mutating the list |

---

## Requirements

- Windows OS (uses `<windows.h>` for UTF-8 console output)
- GCC (MinGW) or any C11-compatible compiler

---

## Build & Run

**Using Make (MinGW):**
```bash
make
./playlist_manager.exe
```

**Manual compilation:**
```bash
gcc -Wall -Wextra -std=c11 -o playlist_manager.exe src/projectDS.c
./playlist_manager.exe
```

> The executable must be run from the project root so that the relative path `data/songs.txt` resolves correctly.

---

## Data File Format

Songs are stored in `src/data/songs.txt` using a pipe-delimited format:

```
id|title|artist|duration_seconds|playCount
```

Example:
```
1|Hotel California|Eagles|390|2
2|Bohemian Rhapsody|Queen|354|0
3|Stairway to Heaven|Led Zeppelin|482|0
```

The file is read on startup and written on exit. You can seed it manually before first run.

---

## Project Structure

```
playlist-ds/
├── src/
│   ├── projectDS.c       # Full source — all data structures, logic, and UI
│   └── data/
│       └── songs.txt     # Persistent playlist storage
├── Makefile
├── .gitignore
└── README.md
```

---

## Author

**Anastasios Soumpakis** — icsd20204  
Department of Informatics & Computer Science, University of the Aegean
