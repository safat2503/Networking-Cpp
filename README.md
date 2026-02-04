# Authors

This project was developed by:

- **Muhammad Hammad Mobin** (har98@txstate.edu)
- **Safat Nayeem** (uzd14@txstate.edu)

# Network Simulation 

This project simulates a basic centralized network where multiple "stations" communicate through a central **Communication Bus Process (CBP)** server. The simulation demonstrates a simplified collision detection and handling mechanism using **Binary Exponential Backoff (BEBO)**.

---

## Project Structure

- **`cbp.c`**: Source code for the Communication Bus Process server.
- **`station.c`**: Source code for the station client.
- **`common.h`**: Header file containing shared data structures, constants, and definitions.
- **`input1.txt`, `input2.txt`, `input3.txt`**: Example input files for the station clients.

---

## How to Compile and Run

### Update CBP IP and Port

Before compiling and running the project, ensure that the **CBP IP** and **CBP Port** in `common.h` are updated to match your machine's configuration. Locate the following lines in `common.h`:

```c
#define CBP_IP "127.0.0.1" // Update this to your machine's IP address if needed
#define CBP_PORT 8080       // Update this to your desired port number
```

- **`CBP_IP`**: Set this to your machine's IP address (e.g., `127.0.0.1` for localhost or the actual IP address for remote communication).
- **`CBP_PORT`**: Set this to an available port number on your machine.

If you want to run the Communication Bus Process server on one machine and the station clients on another machine, update `CBP_IP` in `common.h` on the client machine to the IP address of the server machine.

---

### Compile the Communication Bus Process Server

The Communication Bus Process server uses POSIX threads (`pthread`) to handle multiple client connections concurrently. Use the following command to compile it:

```bash
gcc cbp.c -o cbp -lpthread
```

- **`gcc`**: The GNU C Compiler.
- **`cbp.c`**: The input source file.
- **`-o cbp`**: Specifies the output executable name as `cbp`.
- **`-lpthread`**: Links the POSIX threads library, required for using `pthread_create`, `pthread_mutex_lock`, etc.

---

### Run the Communication Bus Process Server

Start the Communication Bus Process server on the server machine. It will listen for incoming connections from stations.

```bash
./cbp
```

The server will print messages indicating it is running and listening on the defined port (`CBP_PORT` in `common.h`).

---

### Compile the Station Client

The station client code does not require linking extra libraries beyond the standard C libraries. Compile it using:

```bash
gcc station.c -o station
```

- **`gcc`**: The GNU C Compiler.
- **`station.c`**: The input source file.
- **`-o station`**: Specifies the output executable name as `station`.

---

### Run Station Clients

Run one or more station clients on a different machine (or the same machine if testing locally). Each station requires two command-line arguments: its unique ID and the path to its input file.

```bash
./station <station_id> <input_file>
```

- **`<station_id>`**: A unique integer identifying the station (e.g., `1`, `2`, `3`).
- **`<input_file>`**: The path to the text file containing the frames the station should send (e.g., `input1.txt`).

#### Example Usage:

To run three stations using the provided input files:

```bash
# On the client machine (Terminal 1)
./station 1 input1.txt

# On the client machine (Terminal 2)
./station 2 input2.txt

# On the client machine (Terminal 3)
./station 3 input3.txt
```

Each station will connect to the running Communication Bus Process server and start sending frames according to its input file. The Communication Bus Process server will process these frames, simulate collisions (for Part 'A'), and broadcast successful frames (after receiving Part 'B').

---

## Functionality Overview

### 🖧 Communication Bus Process Server
- Acts as a **central hub**.
- Accepts connections from stations.
- Receives frame parts and simulates collisions on the first part ('A') with a certain probability.
- Broadcasts the second part ('B') of frames to all connected stations (except the sender).

### Station Client
- Represents a **node** on the network.
- Reads frame information from an input file.
- Sends frames in two parts ('A' and 'B') to the Communication Bus Process.
- Handles collision responses for part 'A' using **Binary Exponential Backoff (BEBO)**.
- Retries sending until successful or a maximum retry limit is reached.

### Collision Detection & BEBO
- The Communication Bus Process server simulates a collision on the 'A' part of a frame.
- If a collision is detected, the station receives a `COLLISION` status and implements **Binary Exponential Backoff**:
  - Waits for a random duration within an exponentially increasing time window before retrying.

---

## Input File Format

Each line in the input file for a station should follow this format:

```
Frame <frame_no>, To Station <dest_id>
```

- **`<frame_no>`**: The frame number.
- **`<dest_id>`**: The destination station ID.

---

# Features Implemented

## CBP (Communication Bus Process)

The Communication Bus Process server implements the following features:

- **Central Bus Role**: Acts as a central server simulating a shared communication medium.
- **Accepting Multiple Stations**: Uses a listening socket to accept multiple incoming connections.
- **Concurrent Client Handling**: Creates a separate thread for each connected station using `pthread_create`.
- **Receiving Frame Parts**: Receives `FramePart` structures sent by connected stations.
- **Frame Part Identification**: Distinguishes between Part 'A' and Part 'B' of frames.
- **Collision Simulation**: Simulates collisions for Part 'A' with a 33% probability.
- **Status Feedback**: Sends status (`SUCCESS` or `COLLISION`) back to the sending station after receiving Part 'A'.
- **Broadcasting Part B**: Forwards Part 'B' to all other connected stations, simulating broadcasting.
- **Thread Safety**: Uses a mutex to protect shared resources like the `client_sockets` array.
- **Logging**: Logs received frame parts, simulated collisions, and frame transfers.
- **Disconnection Handling**: Handles client disconnections gracefully.
- **Resource Management**: Closes client sockets upon disconnection and manages server socket resources.

## Station Process

The station client implements the following features:

- **Connection to CBP (Communication Bus Process)**: Establishes a TCP connection to the Communication Bus Process server.
- **Input File Parsing**: Reads and parses frame transmission details from an input file.
- **Frame Transmission**: Sends frames to the Communication Bus Process in two parts ('A' and 'B').
- **Collision Detection**: Receives feedback from the Communication Bus Process to detect collisions after sending Part 'A'.
- **Binary Exponential Backoff (BEBO)**: Implements BEBO to handle collisions, including random backoff times and retries.
- **Retry Limit**: Adheres to a maximum retry limit (`MAX_RETRIES`).
- **Part B Transmission**: Sends Part 'B' upon successful acknowledgment of Part 'A'.
- **Logging**: Logs actions such as sending parts, waiting due to collisions, and retry attempts.
- **Error Handling**: Includes checks for argument usage, file operations, and socket connections.
- **Resource Management**: Closes files and sockets upon completion or error.

These features align with the requirements outlined in the project document and ensure robust simulation of the Communication Bus Process.

---

# Screenshots

Below are some screenshots demonstrating the simulation:

1. **Communication Overview**:

   ![Communication Overview](Screenshots/communication.png)

2. **Station 1 Activity**:

   ![Station 1 Activity](Screenshots/station1.png)

3. **Station 2 Activity**:

   ![Station 2 Activity](Screenshots/station2.png)

4. **Station 3 Activity**:

   ![Station 3 Activity](Screenshots/station3.png)

