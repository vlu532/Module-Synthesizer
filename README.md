# Module-Synthesizer

A framework for designing modular structures, real-time state transitions, and spatial rendering pipelines.

Module-Synthesizer is a comprehensive framework designed to simplify the creation of complex, interdependent systems. It allows users to define granular modules, manage dynamic state transitions, and implement spatial systems for rendering and interaction, integrating core mathematical and network utilities throughout the process.

## Features

### Modular System Design
The framework centers around a highly modular architecture, enabling the definition and interaction of independent components.

*   **Module Definition:** Structures provided by `module_design.cpp` and configuration via `module_config.toml` allow for explicit definition of component behavior.
*   **State Management:** Handles real-time state transitions using core systems, facilitating complex interaction sequences between modules.
*   **System Utilities:** Provides essential utilities, including offset allocation, data binding, and core internal stream handling.

### Spatial Rendering Pipelines
A dedicated segment of the framework focuses on the visualization and geometric handling aspects.

*   **Sprite and Geometry:** Implementations for sprite handling, geometric modification, and spatial calculations (`geometry/sprite.cpp`, `geometry/tilemodifier.cpp`).
*   **Sky Rendering:** Specific pipelines for visualizing environmental geometry (`core/geometry/sky_rendering.cpp`).
*   **Data Visualization:** Mechanisms for generating visual outputs, such as pretty printing and widget controls.

### Core Algorithms & Spatial Logic
The framework incorporates advanced algorithms related to state discovery, motion modeling, and indexing.

*   **Kinematics and Trajectory:** Includes implementations for core systems utilized in motion modeling, such as the Unscented Kalman Filter (UKF) implementation (`core/ukf.cpp`).
*   **Indexing and Search:** Advanced data organization capabilities implemented through Hierarchical Navigable Small World (HNSW) index construction (`hnsw_index_construction.cpp`) for efficient data lookup.
*   **Core State Discovery:** Mechanisms like atom discovery and rule data definition underpin the logic governing system state and reactions (`core/atom_discovery.cpp`, `core/rule_data.hpp`).

### Networking and Data Flow
The module supports distributed operation and internal data communication through robust network utilities.

*   **Socket Communication:** Functions for robust connection management, including local stream sockets (`local_stream_socket.cpp`) and local datagram sockets (`local_datagram_socket.hpp`).
*   **Data & Address Handling:** Includes structures for network identity verification (`ipv4_address.cpp`) and local stream handling.

## Setup

The module works with containerized deployment and modular configuration files.

### Prerequisites

*   C++ compiler (for compilation of core logic and source files)
*   Docker (for containerized environment setup)

### Installation

1.  **Clone the repository:**
    ```bash
    git clone https://github.com/vlu532/Module-Synthesizer.git
    cd Module-Synthesizer
    ```

2.  **Build Configuration:**
    System configuration is managed via TOML files located in the root:
    *   `module_config.toml`: Defines module-specific parameters and module structure requirements.
    *   `supabase_config.toml`: Configuration relevant to the data persistence layer (e.g., state server interaction).

3.  **Build Environment (Optional):**
    The project includes a `Dockerfile` for reproducible container build and dependency management for the module services.

## Architecture Overview

The core of Module-Synthesizer operates on three interconnected levels:

1.  **Core Engine:** Contains the fundamental mathematical, state, and logic components (`src/core/`, `src/core/*`) that govern system behavior, geometry, and data operations.
2.  **Layer Modules:** Defines how individual components are structured, allowing modules to interface (e.g., utilizing `core/module_design.cpp` and state mechanisms).
3.  **Interface Layer:** Provides input and external communication methods, handling networking and user interface aspects (`src/network/`, `src/ui/`).