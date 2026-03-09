# Park-IUL – Client-Server Parking Management System with IPC (C)

This project was developed for the **Operating Systems course** at **ISCTE – Instituto Universitário de Lisboa**.

It implements a **client–server parking management system in C** using **System V Inter-Process Communication (IPC)** mechanisms.
The system simulates an automated parking platform where clients request parking access and the server manages parking spaces and vehicle activity.

Compared to the previous version of the project, this implementation introduces **shared memory, semaphores, and message queues** to support communication and synchronization between concurrent processes.

---

# System Architecture

The system follows a **client–server architecture** composed of:

* **Client processes**
* **Main server process**
* **Dedicated server processes**

The main server receives parking requests and creates **dedicated server processes** that manage each client session individually.

Communication and synchronization between processes is implemented using **System V IPC mechanisms**.

---

# IPC Mechanisms Used

The project makes use of several IPC mechanisms provided by Unix systems:

### Message Queues

Used for communication between:

* Clients and the server
* Clients and dedicated server processes

Main operations used:

* `msgget`
* `msgsnd`
* `msgrcv`

---

### Shared Memory

Used to store the **parking database** shared between server processes.

Main operations used:

* `shmget`
* `shmat`
* `shmdt`

The shared memory contains the array representing the parking spaces:

```
lugaresEstacionamento[]
```

---

### Semaphores

Semaphores are used to ensure **mutual exclusion and synchronization** between concurrent processes.

Semaphores used in the system:

* **SEM_MUTEX_BD** – protects access to the parking database
* **SEM_MUTEX_LOGFILE** – protects access to the log file
* **SEM_SRV_DEDICADOS** – barrier synchronization for server shutdown
* **SEM_LUGARES_PARQUE** – controls the number of available parking spaces

Main operations used:

* `semget`
* `semctl`
* `semop`

---

# Project Modules

## `server.c`

The server is responsible for managing parking requests and controlling parking availability.

Main responsibilities:

* Initialize IPC mechanisms (Message Queue, Semaphores, Shared Memory)
* Receive client requests through the message queue
* Create **Dedicated Server processes**
* Manage the parking database stored in shared memory
* Coordinate server shutdown and process synchronization

---

## `Dedicated Server Process`

Each parking request is handled by a **dedicated server process** created using `fork()`.

Responsibilities include:

* Validating client requests
* Reserving a parking space
* Logging vehicle entry and exit
* Monitoring the parking session
* Communicating with the client through message queues
* Releasing the parking space when the vehicle exits

---

## `client.c`

The client module is responsible for interacting with the user.

Main responsibilities:

* Collect vehicle information:

  * License plate
  * Country code
  * Vehicle category
  * Driver name
* Send parking requests to the server
* Receive confirmation messages
* Receive periodic tariff information
* Terminate the parking session when requested

---

# External Tariff Service (FACE)

The system integrates with an **external service (FACE)** that provides the current parking tariff.

The dedicated server processes periodically read the tariff value from a **shared memory segment provided by FACE**, protected by its own semaphore.

Clients may receive periodic tariff updates while the vehicle is parked.

---

# Parking Logs

Parking activity is stored in a **binary log file**:

```
estacionamentos.txt
```

Each entry contains:

* Vehicle information
* Entry timestamp
* Exit timestamp

---

## Header Files

### `common.h`

`common.h` defines the shared data structures, constants, and function prototypes used by both the server and client modules in Project 3.

#### Key Features:

- **Data Structures:**
  - `Viatura` – vehicle information
  - `Estacionamento` – client parking request information
  - `LogItem` – log entry structure
  - `MsgContent` – message structure for IPC between client and server

- **Constants:**
  - IPC constants (Message Types, Semaphore indices, Shared Memory keys, etc.)
  - Status codes: `CLIENT_ACCEPTED`, `ESTACIONAMENTO_TERMINADO`, `INFO_TARIFA`, `TERMINA_ESTACIONAMENTO`
  - Timing constants: `MAX_ESPERA`

- **Function Prototypes:**
  - Server, Dedicated Server, and Client functions

#### Important Notes:

- `common.h` includes `so_utils.h` using an **absolute path**:

```c
#include "/home/so/utils/include/so_utils.h"
```

---

# Technologies Used

* **C programming language**
* **System V IPC**
* **Shared Memory**
* **Semaphores**
* **Message Queues**
* **Unix signals**
* **Process management (`fork`, `wait`)**
* **Binary file operations**

---

# Learning Objectives

This project reinforces several **Operating Systems concepts**, including:

* Inter-process communication
* Process synchronization
* Mutual exclusion using semaphores
* Shared memory management
* Concurrent process coordination
* System-level programming in C

---

# Author

**Rúben Fonseca**

Developed as part of the **Operating Systems course** at
**ISCTE – Instituto Universitário de Lisboa**.
