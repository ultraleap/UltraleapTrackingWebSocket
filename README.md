<p align="center"><img src="assets/icon.png" width="128px" /></p>

# Ultraleap Tracking WebSocket

This modified fork of Ultraleap Tracking WebSocket restores communication between [LeapJS](https://github.com/leapmotion/leapjs)-based projects and Leap Motion Controllers on **macOS** following the removal of WebSocket support from Ultraleap's official software. The end result is a binary wrapped as a macOS `.app` for easy deployment.

To use the prebuilt version, simply download the `.dmg` from this repository's [Releases](https://github.com/JaneTingley/UltraleapTrackingWebSocket/releases), or read on to build from source.

Note that **LeapJS also requires patching** to restore working WebSocket connectivity; see [this Gist](https://gist.github.com/MarkoCindric-xyz/82c4e920d1cc76affbae88831eba694c) for more information.

## Confirmed Working Build Requirements

The prebuilt `.dmg` was built using:

- CMake 4.3.3
- Ultraleap Hyperion v6.2.0
- libwebsockets v4.5.8

## Build Overview

1. Ensure that CMake is installed; it is available via [Homebrew](https://brew.sh/).

2. Download and install the latest version of [Ultraleap's official software](https://www.ultraleap.com/downloads/leap-controller/) based on your macOS architecture (Intel / Apple Silicon).

3. Clone this repository, ensuring submodules are initialized:

   ```sh
   git clone --recurse-submodules https://github.com/JaneTingley/UltraleapTrackingWebSocket.git
   ```

4. Build Ultraleap Tracking WebSocket using CMake. The required `libwebsockets` dependency will be built automatically behind the scenes.

5. The build process will automatically output a macOS `.app` bundle in your build directory, and package it into a distributable `.dmg` disk image. 
   - _Note: You can skip the DMG creation by passing `-DBUILD_DMG=OFF` during the CMake configuration step._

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

4. Build Ultraleap Tracking WebSocket. In a terminal, navigate to the directory where you cloned this repository and run the following commands. `libwebsockets` will be built automatically as part of the process.

   ```sh
   cmake -B build
   cmake --build build
   ```

5. The build process will automatically generate a macOS `.app` bundle (`Ultraleap Tracking Websocket.app`) within your `build` directory, and automatically package it into a `.dmg` (`UltraleapTrackingWebSocket.dmg`) for distribution!
   - _Note: If you are building frequently and want to save time by skipping the DMG packaging step, append `-DBUILD_DMG=OFF` to the `cmake -B build` command in step 4._
