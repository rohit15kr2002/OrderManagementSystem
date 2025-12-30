# Trading System Project

This is a complete Order Management System for trading, designed to be modular, scalable, and production-grade. It consists of multiple components communicating via a message bus (Kafka) and a high-performance socket server (IOCP).

**Note for Beginners**: This project is configured to run in a "Zero-Dependency Simulation Mode" out of the box. It uses a file-based message queue (`simulated_kafka.log`) to mimic Apache Kafka, allowing you to run and test the entire flow without installing complex infrastructure initially.

## Architecture

1.  **Frontend (MFC)**: Windows GUI for traders to submit orders and view fills.
2.  **OMS (Console)**: Central server (IOCP) that manages order state and client connections.
3.  **RMS (Console)**: Risk Management System that approves/rejects orders.
4.  **Gateway (Console)**: Routes orders to the exchange/matching engine.
5.  **MatchingEngine (Console)**: Simulates an exchange, matching Buy/Sell orders.
6.  **OrderGenerator (Console)**: Test tool to generate load.

## Prerequisites

*   **Operating System**: Windows 10, 11, or Server 2019+.
*   **IDE**: Visual Studio 2019 or 2022.
    *   **Workload Required**: "Desktop development with C++". Ensure "MFC for C++" is selected in the installation details.
*   **CMake**: Included with Visual Studio (or install separately).

## Step-by-Step Setup Guide

### 1. Build the Console Components

1.  Open **Visual Studio**.
2.  Select **"Open a local folder"** and navigate to the root of this repository (`TradingSystem/`).
3.  Visual Studio will automatically detect `CMakeLists.txt` and configure the project.
    *   If not, go to `Project` -> `Configure Cache`.
4.  Go to the **Build** menu -> **Build All**.
    *   This compiles `OMS`, `RMS`, `Gateway`, `MatchingEngine`, `OrderGenerator`.
    *   Executables will be in `out/build/x64-Debug/` (or similar, depending on configuration).

### 2. Build the Frontend (GUI)

1.  In Visual Studio, go to `File` -> `New` -> `ProjectFromExistingCode`.
2.  Select "Visual C++" and point to the `Frontend/` folder.
    *   *Alternative*: Create a new **MFC Application** project named `TradingSystemFrontend`.
    *   Copy the `.h` and `.cpp` files from `Frontend/` into your new project folder, replacing the generated ones.
    *   **Important**: In Project Properties -> Linker -> Input -> Additional Dependencies, add `ws2_32.lib`.
3.  Build the Frontend project.

### 3. Running the Simulation (The "Flow")

To see the system in action, you need to run the components in a specific order. You can run them directly from Visual Studio (right-click `CMakeLists.txt` -> Debug) or by opening separate PowerShell/Command Prompt windows for each executable.

**Open 5 Terminal Windows:**

1.  **Terminal 1 (Matching Engine)**:
    ```powershell
    ./MatchingEngine.exe
    ```
    *Status*: Waiting for orders...

2.  **Terminal 2 (Gateway)**:
    ```powershell
    ./Gateway.exe
    ```
    *Status*: Listening for approved orders...

3.  **Terminal 3 (RMS)**:
    ```powershell
    ./RMS.exe
    ```
    *Status*: Listening for new orders...

4.  **Terminal 4 (OMS)**:
    ```powershell
    ./OMS.exe
    ```
    *Status*: IOCP Server started on port 8888. Listening for Kafka...

5.  **Terminal 5 (Order Generator)**:
    ```powershell
    ./OrderGenerator.exe
    ```
    *Action*: This will immediately start sending Buy and Sell orders to the system.

**Observe the Flow**:
*   **Generator** sends to `oms.orders.new` (simulated topic).
*   **RMS** picks it up, logs "Processing", and sends "Approved".
*   **Gateway** sees "Approved", routes to "Engine".
*   **MatchingEngine** receives it, matches Bids/Asks, and sends "Fills".
*   **OMS** receives Fills and updates its state.
*   *Check the log file*: Open `simulated_kafka.log` in a text editor to see the raw message flow.

### 4. Connecting the Frontend

1.  Start the **OMS** (if not running).
2.  Run the **Frontend Application**.
3.  It will automatically connect to `127.0.0.1:8888`.
4.  Enter `AAPL`, `100`, `150.0` and click **Submit**.
5.  Watch the OMS console receive the order, send it to RMS, and flow through the system!

## Moving to Production (Real Kafka & SQL)

This project uses mocks (`FileMessageQueue`, `MockDatabase`) to run easily. To make it production-grade:

1.  **Kafka**:
    *   Install `librdkafka` (via vcpkg: `vcpkg install librdkafka`).
    *   Implement a `KafkaMessageQueue` class inheriting from `IMessageQueue` that uses the `rdkafka` C++ API.
    *   Replace `FileMessageQueue` with `KafkaMessageQueue` in `main.cpp`.

2.  **SQL Server**:
    *   Install ODBC Driver for SQL Server.
    *   Implement `SqlDatabase` inheriting from `IDatabase`.
    *   Update `OrderManager` to persist orders to SQL.

3.  **JSON**:
    *   The current project uses basic manual string parsing.
    *   Install `nlohmann-json` (`vcpkg install nlohmann-json`).
    *   Replace `parseOrder` logic with `nlohmann::json::parse()`.
