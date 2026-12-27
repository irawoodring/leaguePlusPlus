# Setting up your computer

This guide takes you from an empty computer to a running game. Follow the part
for your system, and then [build and play](#build-and-play).

You need four tools:

| Tool | What it does |
|---|---|
| Git | Downloads the code, and keeps track of your changes |
| A C++ compiler | Turns C++ into a program |
| CMake (3.25 or newer) | Works out how to build the project |
| Ninja | Does the building, quickly |

You also need an internet connection for the first build, and a few gigabytes of
free space.

**How to read the commands:** type them one line at a time, press Enter, and wait
for each one to finish. If one of them reports an error, stop there. The next one
will not work either. Look at [When something goes wrong](#when-something-goes-wrong).

## Windows

1. Install **Git** from [git-scm.com](https://git-scm.com/downloads/win). The
   suggested answers are fine.
2. Install **Visual Studio Community** from
   [visualstudio.microsoft.com](https://visualstudio.microsoft.com/downloads/).
   This is not the same as Visual Studio Code!
3. The installer asks which "workloads" you want. Tick **Desktop development with
   C++**. On the right, check that **C++ CMake tools for Windows** is ticked as
   well. Together they contain the compiler, CMake and Ninja.
4. Open the Start menu, type `x64 Native Tools`, and open the **x64 Native Tools
   Command Prompt**.

**Always use that window for this project.** An ordinary Command Prompt or
PowerShell does not know where the compiler is.

Check that everything is there. Each line should print some text, and not "is not
recognized":

```bat
git --version
cmake --version
ninja --version
cl
```

If only `cmake` or `ninja` is missing, install them by themselves, and then open a new
x64 Native Tools window:

```bat
winget install Kitware.CMake
winget install Ninja-build.Ninja
```

The window starts in a folder that belongs to Visual Studio. Go to your own folder
before you continue:

```bat
cd /d %USERPROFILE%
```

## macOS

1. Open **Terminal**. (Press Command and Space, and type `terminal`.)
2. Install Apple's compiler and Git. A window opens and asks you to agree:

   ```bash
   xcode-select --install
   ```

3. Install [Homebrew](https://brew.sh), which installs other tools. Copy the
   command from its web page. At the end, it may ask you to run a few more
   commands. Do not skip those.
4. Install CMake and Ninja:

   ```bash
   brew install cmake ninja
   ```

Check that everything is there. Each line should print a version:

```bash
git --version
cmake --version
ninja --version
clang++ --version
```

## Linux

These commands are for **Ubuntu 24.04** or newer, and other systems based on it.
The long list is what SDL needs to open windows and play sound.

```bash
sudo apt-get update
```

```bash
sudo apt-get install -y git g++ cmake ninja-build pkg-config \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev \
  libxi-dev libxss-dev libxtst-dev libxkbcommon-dev libwayland-dev \
  libdecor-0-dev libdrm-dev libgbm-dev libgl1-mesa-dev \
  libegl1-mesa-dev libasound2-dev libpulse-dev libpipewire-0.3-dev \
  libudev-dev libdbus-1-dev
```

Another kind of Linux? SDL has a
[list of packages](https://wiki.libsdl.org/SDL3/README-linux) for several of them.

Check that everything is there. CMake must be 3.25 or newer:

```bash
git --version
cmake --version
ninja --version
g++ --version
```

## Build and play

These commands are the same on every system. Choose a folder that is **not** inside
OneDrive, iCloud or Dropbox, because they can interfere with the build.

Download the code, and go into its folder:

```bash
git clone https://github.com/irawoodring/leaguePlusPlus.git
cd leaguePlusPlus
```

Make a plan. The first time, this also downloads the libraries, so it takes a
while:

```bash
cmake --preset debug
```

Build. The first time takes a few minutes, because it compiles the libraries too.
After that, it only compiles what you have changed:

```bash
cmake --build --preset debug
```

Play Pong. On macOS and Linux:

```bash
./build/pong
```

On Windows:

```bat
build\pong
```

Press Space to start, and move with W and S. Escape quits. Then try `platformer`
in the same way.

Finally, run the tests. They should all pass:

```bash
ctest --preset debug
```

**That's it!** From now on, there are only two things to repeat: change the code,
and run `cmake --build --preset debug`.

## Choosing an editor

Any text editor will do. [Visual Studio Code](https://code.visualstudio.com) is
free, and works on every system. Open the whole `leaguePlusPlus` folder in it, and
not only one file. When it offers to install the C++ extension, say yes.

On Windows, start it from the x64 Native Tools window, so that it can find the
compiler too:

```bat
code .
```

## When something goes wrong

Read the **first** error, not the last. The later ones are often caused by it.

| What you see | What to do |
|---|---|
| `cmake` is not recognized, or command not found | On Windows, use the x64 Native Tools window. If you do, run the Visual Studio Installer again, and check what is ticked, as described above. On macOS, finish the steps that Homebrew printed. Then open a new window. |
| `No CMAKE_CXX_COMPILER could be found` | The compiler is missing. On Windows, you are probably in the wrong window. On macOS, run `xcode-select --install`. After that, run `cmake --fresh --preset debug`. |
| `invalid active developer path` (macOS) | Run `xcode-select --install`. This can happen after a system update. |
| `unable to find a build program corresponding to "Ninja"` | Ninja is missing. Install it as described above. |
| `CMake 3.25 or higher is required` | Your CMake is too old. On an older Ubuntu, run `sudo apt-get remove cmake`, and then `sudo snap install cmake --classic`. |
| `Could not read presets` or `No such preset` | You are in the wrong folder. Use `cd` to go to `leaguePlusPlus`, where `CMakePresets.json` is. |
| `Failed to clone repository` | The libraries could not be downloaded. Check your connection, and try again. Some school networks block this, so try another one. |
| SDL could not find X11 or Wayland (Linux) | Some of the packages are missing. Install the long list above, and run `cmake --fresh --preset debug`. |
| `cannot open file 'pong.exe'` (Windows) | The game is still running. Close it, and build again. |
| `undefined symbol`, `undefined reference` or `unresolved external symbol` | You have added a `.cpp` file, but it is not on the list in `CMakeLists.txt`. |
| The cache "is different than the directory" | You have moved the project. Delete the `build` folder, and start again from `cmake --preset debug`. |
| The program stops with `ERROR: AddressSanitizer` | The build is fine! This is a mistake in the C++ code. Look for the first line that names one of your files. |

Still stuck? Ask for help, and send these three things: the command that you
typed, the first error **as text** and not as a photo, and which system you use.
