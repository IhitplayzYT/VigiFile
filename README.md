# VigiFile

A lightweight file system monitoring tool for Linux that observes file changes and logs them with timestamps. VigiFile uses the inotify API to monitor directories for file system events in real-time.

## Why VigiFile?

VigiFile was created to provide a simple, efficient way to monitor file system changes without the overhead of complex monitoring systems. It's particularly useful for:

- Development environments where you need to track file modifications
- Security auditing and monitoring
- Automated build systems that need to react to file changes
- Debugging file system issues

## Features

- **Real-time monitoring**: Watches directories and subdirectories recursively
- **Comprehensive event tracking**: Captures all inotify events (access, modify, create, delete, move, etc.)
- **Timestamped logging**: All events are logged with precise timestamps
- **Flexible filtering**: Include/exclude specific paths using patterns
- **Custom log files**: Specify your own log file path
- **Lightweight**: Minimal resource usage, written in C

## Dependencies

VigiFile requires a Linux system with the following:

- **GCC** (GNU Compiler Collection) - for compiling the C code
- **Linux kernel** with inotify support (kernel 2.6.13 or later)
- **Standard C library** (glibc)


## Installation

### Building from Source

1. Clone the repository:
```bash
git clone <repository-url>
cd VigiFile
```

2. Compile using the provided Makefile:
```bash
make
```

This will create the `VigiFile` executable in the current directory.

3. (Optional) Install system-wide:
```bash
sudo cp VigiFile /usr/local/bin/
```

### Cleaning Build Files

To clean build artifacts:
```bash
make clean
```

## Usage

### Basic Usage

Watch the current directory (logs to `vigifile.log` by default):
```bash
./VigiFile
```

### Command-Line Options

```
Usage: VigiFile [-I=include_pattern] [-E=exclude_pattern] [-L=log_file_path]

Options:
  -I=pattern    Include only paths matching pattern
  -E=pattern    Exclude paths matching pattern
  -L=path       Log file path (default: vigifile.log)
  -h, --help    Show this help message
```

### Examples

**Watch current directory with default logging:**
```bash
./VigiFile
```

**Watch only the `src` directory:**
```bash
./VigiFile -I=src
```

**Exclude the `.git` directory from watching:**
```bash
./VigiFile -E=.git
```

**Log to a custom file:**
```bash
./VigiFile -L=/var/log/vigifile.log
```

**Combine multiple options:**
```bash
./VigiFile -I=src -E=.git -L=project_changes.log
```

**Watch multiple directories (by running multiple instances):**
```bash
./VigiFile -I=src -L=src.log &
./VigiFile -I=tests -L=tests.log &
```

## Stopping VigiFile

Press `Ctrl+C` to gracefully stop VigiFile. The program will close the log file and exit cleanly.

## Log File Format

VigiFile logs events in the following format:

```
[YYYY-MM-DD HH:MM:SS] [MASK=0xHEX COOKIE=N] File=filename
  EVENT_TYPE: description
```

### Event Types

VigiFile tracks the following inotify events:

- **IN_ACCESS**: File was accessed
- **IN_ATTRIB**: Metadata changed (permissions, timestamps, etc.)
- **IN_CLOSE_WRITE**: Writable file was closed
- **IN_CLOSE_NOWRITE**: Non-writable file was closed
- **IN_OPEN**: File was opened
- **IN_CREATE**: File/directory was created
- **IN_DELETE**: File/directory was deleted
- **IN_DELETE_SELF**: Watched object was deleted
- **IN_MODIFY**: File was modified
- **IN_MOVE_SELF**: Watched object was moved
- **IN_MOVED_FROM**: File was moved out (with cookie for rename tracking)
- **IN_MOVED_TO**: File was moved in (with cookie for rename tracking)
- **IN_IGNORED**: Watch was removed
- **IN_Q_OVERFLOW**: Event queue overflow
- **IN_UNMOUNT**: Filesystem was unmounted

### Example Log Output

```
[2026-09-10 11:42:15] [MASK=0x2 COOKIE=0] File=test.txt
  IN_MODIFY: file modified
[2026-09-10 11:42:16] [MASK=0x8 COOKIE=0] File=test.txt
  IN_CLOSE_WRITE: writable file closed
[2026-09-10 11:42:20] [MASK=0x100 COOKIE=123] File=newfile.txt
  IN_CREATE: file/directory created
[2026-09-10 11:42:21] [MASK=0x400 COOKIE=123] File=newfile.txt
  IN_MOVED_FROM: moved out (cookie=123)
[2026-09-10 11:42:21] [MASK=0x200 COOKIE=123] File=newfile.txt
  IN_MOVED_TO: moved in (cookie=123)
```

## How It Works

VigiFile uses the Linux inotify subsystem to monitor file system events:

1. **Initialization**: Creates an inotify instance and recursively adds watches to directories
2. **Event Loop**: Uses `select()` to wait for inotify events
3. **Event Processing**: Reads events from the inotify queue and parses them
4. **Logging**: Writes each event with a timestamp to both stdout and the log file
5. **Cleanup**: Properly closes watches and log files on exit

## Limitations

- **Watch limits**: Linux systems have a limit on the number of inotify watches (typically 8192)
- **No content diffing**: Only tracks that files changed, not what changed

## Troubleshooting

### "Failed to open log file" error

Ensure you have write permissions for the log file location:
```bash
# Use a location you can write to
./VigiFile -L=./vigifile.log
```

### "inotify_init1" error

This may indicate you've reached the system's inotify watch limit. Increase it:
```bash
# Check current limit
cat /proc/sys/fs/inotify/max_user_watches

# Temporarily increase limit (requires root)
sudo sysctl fs.inotify.max_user_watches=524288

# Permanently increase limit
echo "fs.inotify.max_user_watches=524288" | sudo tee -a /etc/sysctl.conf
sudo sysctl -p
```

### High CPU usage

If VigiFile uses high CPU, you may be watching too many directories. Use the `-E` option to exclude directories you don't need to monitor:
```bash
./VigiFile -E=node_modules -E=.git -E=build
```

## Development

### Project Structure

```
VigiFile/
├── include/
│   └── VigiFile.h       # Header file with declarations
├── src/
│   ├── main.c           # Main program entry point
│   ├── VigiFile.c       # Core functionality
│   └── queue.c          # Queue implementation for directory traversal
├── Makefile             # Build configuration
├── README.md            # This file
└── LICENSE              # GPL-3.0 license
```

### Building with Debug Symbols

The Makefile includes debug symbols by default (`-g` flag). To build without debug symbols for production:

```bash
make CFLAGS="-O2 -Wall -Wextra -pedantic -std=c2x -Iinclude"
```

## License

VigiFile is licensed under the GPL-3.0 license. See the LICENSE file for details.

## Contributing

Contributions are welcome! Please feel free to submit issues or pull requests.

## Author

Created as a lightweight file system monitoring solution for Linux environments.
