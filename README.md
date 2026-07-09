<p align="center"><img src="assets/icon.png" width="128px" /></p>

# Ultraleap Tracking WebSocket

This is a full rewrite of Ultraleap Tracking WebSocket, which restores communication between [LeapJS](https://github.com/leapmotion/leapjs)-based projects and Leap Motion Controllers on **macOS** following the removal of WebSocket support from Ultraleap's official software. The end result is a binary wrapped as a macOS `.app` for easy deployment.

To use the prebuilt version, simply download the `.dmg` from this repository's [Releases](https://github.com/JaneTingley/UltraleapTrackingWebSocket/releases), or read on to build from source.

Note that **LeapJS also requires patching** to restore working WebSocket connectivity; see [this Gist](https://gist.github.com/MarkoCindric-xyz/82c4e920d1cc76affbae88831eba694c) for more information.

## Confirmed Working Build Requirements

The prebuilt `.dmg` was built using:

- CMake 4
- Ultraleap Hyperion v6.2.0
- libwebsockets v4.5.8

## Build Overview

1. Ensure that CMake is installed; it is available via [Homebrew](https://brew.sh/).

2. Download and install the latest version of [Ultraleap's official software](https://www.ultraleap.com/downloads/leap-controller/) based on your macOS architecture (Intel / Apple Silicon).

3. Clone this repository, ensuring submodules are initialized:

   ```sh
   git clone --recurse-submodules https://github.com/JaneTingley/UltraleapTrackingWebSocket.git
   ```

4. Build Ultraleap Tracking WebSocket using CMake. The required `libwebsockets` dependency will be built automatically from a submodule.

5. The build process will automatically output a macOS `.app` bundle in your build directory. If doing a release build, you can append `-DBUILD_DMG=ON` to the CMake configuration step to automatically package it into a distributable `.dmg` disk image.

## Usage

You can run the application directly from the terminal or simply double-click the `.app` bundle.

### Command-Line Arguments

- `--simulate` or `-s`: Run the server using a simulated tracking provider instead of hardware polling. This will stream a virtual hand moving in a circle, making it possible to test client integrations without requiring a physical Leap Motion device or SDK runtime.

```sh
./build/Ultraleap-Tracking-Websocket.app/Contents/MacOS/Ultraleap-Tracking-Websocket --simulate
```

### Testing the Server

A simple Python test script is included to quickly verify that the server is broadcasting tracking frames.

1. Ensure you have [uv](https://github.com/astral-sh/uv) installed (e.g., via Homebrew with `brew install uv`).
2. Start the WebSocket server (in a separate terminal or in the background). You can test without hardware using the `--simulate` flag:
   ```sh
   ./build/Ultraleap-Tracking-Websocket.app/Contents/MacOS/Ultraleap-Tracking-Websocket --simulate &
   ```
3. Run the test script using `uv`, which will automatically fetch the required `websockets` dependency in an isolated, ephemeral environment and execute the script instantly:
   ```sh
   uv run --with websockets test_ws.py
   ```

## Build (Detail)

1. Ensure that **CMake** is installed. This can be done using [Homebrew](https://brew.sh/).
   - To install Homebrew, open a terminal and run the following command:

   ```sh
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   ```

   - To install CMake, once Homebrew is installed, run:

   ```sh
   brew install cmake
   ```

2. From [Ultraleap's official website](https://www.ultraleap.com/downloads/leap-controller/), find and retrieve the latest version of their official Leap Motion Controller software for your Mac's particular architecture (Intel / Apple Silicon). Ensure that the software installs to the default `/Applications` directory.

   This step is necessary because the macOS version of the LeapSDK is bundled within the resulting `Ultraleap Hand Tracking.app`.

3. Clone this repository, making sure to clone its submodules:

   ```sh
   git clone --recurse-submodules https://github.com/JaneTingley/UltraleapTrackingWebSocket.git
   ```

4. Build Ultraleap Tracking WebSocket. `libwebsockets` will be built automatically as part of the process. In a terminal, navigate to the directory where you cloned this repository and run the commands for either a **Development Build** or **Release Build**:

   **Development Build (Fast, native architecture, no DMG):**
   ```sh
   cmake -B build
   cmake --build build
   ```
   _This produces a `.app` bundle optimized for your current machine architecture._

   **Release Build (Universal binary, builds a DMG for distribution):**
   ```sh
   cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" -DBUILD_DMG=ON
   cmake --build build --config Release
   ```
   _The `-DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"` flag ensures that the project is compiled as a Universal macOS Binary running natively on both Intel and Apple Silicon Macs. The `-DBUILD_DMG=ON` flag tells the build system to automatically package the `.app` into a distributable `.dmg` (`UltraleapTrackingWebSocket.dmg`)._

5. Your built macOS `.app` bundle (`Ultraleap Tracking Websocket.app`) and (if requested) `.dmg` will be available inside your `build` directory.
