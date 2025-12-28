# NEXUS MONITOR // SYSTEM CORE

![Status](https://img.shields.io/badge/STATUS-OPERATIONAL-green) ![Platform](https://img.shields.io/badge/PLATFORM-WIN32-blue) ![Lang](https://img.shields.io/badge/LANGUAGE-C99-orange)

**Nexus Monitor** is an ultra-lightweight, high-performance system monitoring tool designed with a cyberpunk aesthetic. It provides a real-time visualization of your system's heartbeat, rendering raw data into a sci-fi interface without the overhead of modern web-based frameworks.

## // FEATURES

*   **Zero Dependencies**: Built entirely in **ANSI C** using the native Win32 API. No Electron, no .NET, no bloat.
*   **Holographic Visuals**: Features a real-time rotating 3D wireframe engine and floor grid.
*   **Matrix Rain Engine**: A background digital rain effect to immerse you in the data stream.
*   **Real-Time Telemetry**:
    *   Global CPU Load with historical visual graph.
    *   Physical Memory (RAM) usage.
    *   System Uptime ticker.
*   **Self-Contained Installer**: Includes a custom-built installer that deploys the monitor as a single portable executable.

## // VISUALS

> *"The system is alive."*

The interface combines a retro-terminal feel with modern smooth 60FPS rendering. It draws a historical graph of your CPU usage while a 3D construct rotates in the center, symbolizing the core processing unit.

## // BUILD PROTOCOL

To compile the source code from scratch, you need a GCC toolchain (MinGW or similar) on Windows.

1.  **Clone the Repository**:
    ```bash
    git clone https://github.com/SERRAJOthman/NexusMonitor.git
    cd NexusMonitor
    ```

2.  **Execute Build Script**:
    Run the provided batch file to compile the app, the icon generator, and the installer.
    ```cmd
    build.bat
    ```

3.  **Deploy**:
    Run `installer.exe` -> Click **INSTALL SYSTEM**.

## // TECHNICAL SPECIFICATIONS

*   **Language**: C99
*   **Graphics**: GDI (Graphics Device Interface) with Double Buffering
*   **Architecture**: Event-driven Win32 Message Loop
*   **Memory Footprint**: < 2MB (approx)

---

*Est. 2025 // Nexus Corp*
