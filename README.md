<div align="center">

# Distributed Compute Engine

**A C++20 distributed computing engine for orchestrating workloads across heterogeneous machines.**

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)
![Networking](https://img.shields.io/badge/Network-TCP%2FIPv4-2563EB?style=flat-square)
![Concurrency](https://img.shields.io/badge/Concurrency-std%3A%3Athread-0D9488?style=flat-square)
![Build](https://img.shields.io/badge/Build-Make-475569?style=flat-square)
![Status](https://img.shields.io/badge/Status-Active%20Development-EA580C?style=flat-square)

[Overview](#overview) · [Current implementation](#current-implementation) · [Architecture](#architecture) · [Getting started](#getting-started) · [Roadmap](#roadmap) · [Development timeline](#development-timeline)

</div>

---

## Overview

Distributed Compute Engine is a systems engineering project designed to aggregate computing resources across a personal homelab. Its goal is to provide a centralized interface through which clients can submit workloads, a coordinator can discover and schedule available compute resources, and remote workers can execute jobs and return their results.

The engine is being developed from the ground up in C++20 using POSIX sockets, multithreading, explicit resource ownership, and custom networking and job-management abstractions. It is intended to support heterogeneous hardware, including lightweight Raspberry Pi infrastructure, x86 machines, and GPU-equipped workstations.

The project explores the underlying engineering challenges of distributed systems: reliable communication over TCP, concurrent state management, workload scheduling, resource discovery, fault tolerance, and separation of control traffic from bulk data transfer.

> [!IMPORTANT]
> **Development checkpoint: December 21, 2026** — [`a7c5203`](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/a7c5203fd3021b4febb81b8f66916c1bb75a333e)
>
> The multithreaded TCP server, client management, message framing, protocol parser, worker registry, and in-memory job manager are implemented at the source-code level. The worker and job-management components are not yet wired into the server's message-dispatch loop. The server currently binds to localhost; complete remote workload execution is a planned capability, not a working feature.

## Current implementation

| Subsystem | Status | Current capability |
| :--- | :--- | :--- |
| Socket abstraction | **Implemented** | Move-only RAII ownership of POSIX socket file descriptors, send and receive wrappers, and synchronized full-message sending. |
| TCP server | **Integrated** | IPv4 TCP listener on `127.0.0.1:9000`, backlog of 128, accepting multiple simultaneous connections. |
| Concurrent connection handling | **Integrated** | Detached per-client receive threads and a separate server console thread. |
| Client management | **Integrated** | Mutex-protected connection registry, shared socket ownership, targeted messages, broadcasting, and connection cleanup. |
| TCP message framing | **Integrated** | Per-connection receive buffer, newline-delimited message extraction, and 64 KiB message-length limit. |
| Protocol parser | **Implemented** | Command-to-enum mapping with payload extraction and unknown-command classification; not yet invoked by the server loop. |
| Client role management | **Implemented** | Connection roles, initially unregistered clients, and role registration and lookup methods; protocol-based registration is pending. |
| Worker management | **Implemented** | Worker registration/removal, last-heartbeat timestamps, busy-state tracking, available-worker snapshots, and worker lookup. |
| Job management | **Implemented** | In-memory job records, monotonically increasing job IDs, FIFO queue, assignment, completion, failure, and result storage. |
| Scheduler & worker execution | **Planned** | Automatic job dispatch, remote execution, resource-aware worker selection, and result delivery. |
| Multi-host & storage integration | **Planned** | LAN/overlay networking, Raspberry Pi coordinator, GPU workers, and NAS-backed workload data. |

**Integrated** means invoked by the current server runtime. **Implemented** means the component exists in source code, although its complete runtime integration or validation may still be pending.

### Networking and concurrency

- **Ownership:** `Socket` owns its file descriptor and closes it on destruction. Copying is disabled and moves transfer ownership.
- **Transmission:** `sendAll()` loops over partial writes while holding a per-socket mutex to prevent concurrent messages from interleaving.
- **Reception:** The server reads TCP chunks into a per-client buffer, reconstructs newline-delimited messages, and rejects oversized frames.
- **Connection management:** `ClientManager` protects its registry with a mutex. Socket pointers are copied or snapshotted under the lock before sending outside it.
- **Console:** The operator can send to a specific connected file descriptor or broadcast to all connected clients.
- **Disconnect handling:** The receive handler removes a client from the connection registry when its loop exits. The process ignores `SIGPIPE`.

### Worker management

The `WorkerManager` class in [`WorkerManager.hpp`](include/networking/WorkerManager/WorkerManager.hpp) stores worker metadata independently of the client connection registry.

| Method | Purpose |
| :--- | :--- |
| `addWorker()` / `removeWorker()` | Maintain the worker registry. |
| `updateHeartbeat()` | Record the most recent heartbeat using a monotonic clock. |
| `setBusy()` | Track whether a worker is assigned work. |
| `getAvailableWorkers()` | Return a snapshot of workers not marked busy. |
| `getWorker()` | Retrieve worker metadata by file descriptor. |

The current availability check considers the busy flag, not heartbeat age or hardware capacity. Heartbeat expiry, health monitoring, and resource matching are future scheduler responsibilities.

### Job management

[`JobManager.hpp`](include/jobs/JobManager/JobManager.hpp) provides the engine's in-memory job lifecycle. Each job tracks its ID, submitting client, optional assigned worker, payload, execution status, and result.

| Method | Purpose |
| :--- | :--- |
| `submitJob()` | Allocate a job ID, store the job, and enqueue it. |
| `getJob()` | Retrieve an existing job by ID. |
| `peekNextJob()` | Inspect the head of the FIFO queue without removing it. |
| `assignJob()` | Assign the queued head job to a worker and transition it to running. |
| `completeJob()` | Verify the running job's assigned worker and store its result. |
| `failJob()` | Verify the running job's assigned worker and record failure. |

The queue and job records share a mutex. Assignment checks that the job is queued and at the front of the pending queue; completion and failure check that the reporting worker matches the assignment.

```mermaid
stateDiagram-v2
    [*] --> Queued: submitJob
    Queued --> Running: assignJob
    Running --> Completed: completeJob
    Running --> Failed: failJob
    Completed --> [*]
    Failed --> [*]
```

This is the implemented **in-memory state model**, not an end-to-end execution pipeline yet. Retry, cancellation, persistent storage, and requeueing are not currently implemented.

## Architecture

### Current: localhost networking prototype

```mermaid
flowchart TB
    A["TCP client A"] -->|"Newline-delimited messages"| S
    B["TCP client B"] -->|"Newline-delimited messages"| S

    subgraph Runtime["Current server runtime"]
        S["TcpServer<br/>127.0.0.1:9000"]
        S --> H["Per-client receive threads"]
        H --> F["Receive buffer + message framing"]
        F --> L["Server message log"]
        S --> CM["ClientManager<br/>Active sockets"]
        H -->|"Remove disconnected client"| CM
        C["Operator console thread"] -->|"send / broadcast"| CM
    end

    CM -->|"Targeted / broadcast messages"| A
    CM -->|"Targeted / broadcast messages"| B

    subgraph Components["Implemented components — integration pending"]
        P["MessageParser<br/>Command + payload"]
        R["Client role registration"]
        W["WorkerManager<br/>Heartbeat + busy state"]
        J["JobManager<br/>FIFO queue + job states"]
    end

    F -.->|"Future routing"| P
    P -.-> R
    P -.-> W
    P -.-> J

    classDef runtime fill:#dbeafe,stroke:#2563eb,color:#172554;
    classDef pending fill:#fef3c7,stroke:#d97706,color:#451a03;
    class S,H,F,L,CM,C runtime;
    class P,R,W,J pending;
```

Solid arrows represent the current runtime paths; dotted arrows represent the planned integration. Connections are currently local to the host running the coordinator.

### Target: distributed homelab topology

The intended design separates the **control plane**, responsible for coordination and scheduling, from the **data plane**, responsible for moving datasets, models, and job artifacts.

```mermaid
flowchart TB
    subgraph Access["Client layer"]
        MAC["Developer workstation / MacBook"]
        REM["Other authorized clients"]
    end

    subgraph Control["Control plane"]
        CO["Raspberry Pi coordinator<br/>TCP protocol + client registry"]
        WM["Worker registry<br/>Heartbeat + capacity"]
        JM["Job manager<br/>Queue + lifecycle"]
        SCH["Resource-aware scheduler"]
        CO --> WM
        CO --> JM
        WM --> SCH
        JM --> SCH
        SCH --> CO
    end

    subgraph Compute["Compute plane"]
        GPU1["Ubuntu workstation<br/>NVIDIA RTX 3080"]
        GPU2["Windows workstation<br/>NVIDIA RTX 5070"]
        EXTRA["Additional CPU / GPU workers"]
    end

    subgraph Storage["Data plane"]
        GATE["Raspberry Pi file-transfer gateway"]
        NAS[("NAS shared storage<br/>Datasets · Models · Artifacts")]
        GATE <-->|"Bulk file transfer"| NAS
    end

    MAC <-->|"Submit jobs / receive results"| CO
    REM <-->|"Authorized network access"| CO
    CO <-->|"Assignments / heartbeats / results"| GPU1
    CO <-->|"Assignments / heartbeats / results"| GPU2
    CO <-->|"Assignments / heartbeats / results"| EXTRA
    MAC <-->|"Upload / retrieve data"| GATE
    GPU1 -.->|"Read inputs / write artifacts"| NAS
    GPU2 -.->|"Read inputs / write artifacts"| NAS
    EXTRA -.->|"Read inputs / write artifacts"| NAS

    classDef control fill:#dbeafe,stroke:#2563eb,color:#172554;
    classDef compute fill:#dcfce7,stroke:#16a34a,color:#14532d;
    classDef storage fill:#ede9fe,stroke:#7c3aed,color:#2e1065;
    class CO,WM,JM,SCH control;
    class GPU1,GPU2,EXTRA compute;
    class GATE,NAS storage;
```

**Planned topology — not yet deployed by this repository.** The hardware represents the intended homelab targets. The exact storage-transfer protocol, network configuration, and worker platform support are still to be finalized.

| Node | Intended responsibilities |
| :--- | :--- |
| Raspberry Pi coordinator | Lightweight, always-on entry point; maintains connections, registry state, job queues, and scheduling decisions. |
| Ubuntu GPU worker (RTX 3080) | Primary remote execution node for compute-intensive CPU and GPU workloads. |
| Windows GPU worker (RTX 5070) | Additional compute capacity; requires a compatible worker implementation or a suitable Linux environment. |
| Raspberry Pi transfer gateway | Dedicated service for moving large files without burdening the coordinator's control channel. |
| NAS | Shared storage for workload inputs, model files, job outputs, and other artifacts. |
| Client machines | Submit jobs, query their status, receive results, and retrieve artifacts. |

Remote communication is intended to operate on a trusted LAN or private overlay network (such as Tailscale), with explicit access controls. The current loopback-only listener must be changed and secured before external connections are possible.

### Intended end-to-end job workflow

```mermaid
sequenceDiagram
    participant Client
    participant Coordinator
    participant Scheduler
    participant Worker

    Worker->>Coordinator: REGISTER_WORKER
    Client->>Coordinator: REGISTER_CLIENT
    Client->>Coordinator: SUBMIT_JOB
    Coordinator->>Scheduler: Enqueue job
    Worker->>Coordinator: HEARTBEAT
    Scheduler->>Coordinator: Select available worker
    Coordinator->>Worker: ASSIGN_JOB
    Worker->>Worker: Execute workload
    Worker->>Coordinator: JOB_RESULT
    Coordinator->>Client: Deliver status and result
```

The sequence illustrates the **target behavior**. The current code defines a parser vocabulary and job-management primitives, but the network handlers, worker executable, scheduler, and result-delivery protocol have not yet been connected.

## Protocol

The foundation of the application protocol is plain-text, newline-delimited messages over TCP. The parser separates a command token from the remainder of the message, exposing a `MessageType` and string payload.

```text
COMMAND [payload]\n
```

| Command | Intended direction | Purpose |
| :--- | :--- | :--- |
| `REGISTER_CLIENT` | Client → Coordinator | Identify a workload-submitting client. |
| `REGISTER_WORKER` | Worker → Coordinator | Register a compute node. |
| `HEARTBEAT` | Worker → Coordinator | Report worker liveness. |
| `SUBMIT_JOB` | Client → Coordinator | Submit a workload request. |
| `ASSIGN_JOB` | Coordinator → Worker | Dispatch a selected job. |
| `JOB_STATUS` | Client ↔ Coordinator | Query or communicate lifecycle status; exact semantics pending. |
| `JOB_RESULT` | Worker → Coordinator | Report a completed workload's result. |
| `ERROR` | Coordinator → Client / Worker | Reserved error token; currently parsed as `Unknown`. |

The command names exist in [`MessageParser.hpp`](include/protocol/MessageParser/MessageParser.hpp). Payload schemas, acknowledgments, job ID serialization, authentication, and command routing are still under development.

## Repository structure

```text
distributed-compute-engine/
├── main.cpp                         # Server entry point, console, receive threads
├── Makefile                         # Build, run, debug, clean
├── README.md
└── include/
    ├── networking/
    │   ├── Socket/
    │   │   ├── Socket.hpp           # RAII socket ownership and I/O
    │   │   └── Socket.cpp
    │   ├── TcpServer/
    │   │   ├── TcpServer.hpp        # TCP bind, listen, accept
    │   │   └── TcpServer.cpp
    │   ├── ClientManager/
    │   │   ├── ClientManager.hpp    # Connection registry and messaging
    │   │   └── ClientManager.cpp
    │   ├── WorkerManager/
    │   │   ├── WorkerManager.hpp    # Worker registry and heartbeats
    │   │   └── WorkerManager.cpp
    │   ├── ClientInfo.hpp           # Client metadata
    │   ├── ClientRole.hpp           # Client role model
    │   └── WorkerInfo.hpp           # Worker metadata
    ├── protocol/
    │   ├── MessageType.hpp          # Protocol command types
    │   └── MessageParser/
    │       ├── MessageParser.hpp    # Command and payload parsing
    │       └── MessageParser.cpp
    ├── jobs/
    │   ├── JobInfo.hpp              # Job metadata and results
    │   ├── JobStatus.hpp            # Job lifecycle states
    │   └── JobManager/
    │       ├── JobManager.hpp       # FIFO queue and state transitions
    │       └── JobManager.cpp
    └── class-management/
        └── ClientManagerCmdType.hpp # Console command classification
```

## Getting started

### Prerequisites

- macOS or Linux with POSIX networking support
- A C++20-capable compiler (`g++` in the supplied Makefile)
- GNU Make or a compatible `make` implementation
- Netcat (`nc`) for manually testing socket connections

### Build and start the coordinator

```bash
git clone https://github.com/SandeepSawhney2015/distributed-compute-engine.git
cd distributed-compute-engine
make
./server
```

The supplied Makefile builds the server with C++20, thread support, compiler warnings, and optimization. Additional targets:

```bash
make run       # Build and start the server
make debug     # Produce server_debug with debugging symbols
make clean     # Remove build outputs
```

### Try the networking prototype

Open two additional terminals and run the following command in each:

```bash
nc 127.0.0.1 9000
```

Type a line into either Netcat session and press Enter. The server logs that client's message. The server console prints a file descriptor when each client connects; use that descriptor to target a connection.

In the **server console**, enter:

```text
send 4 Hello from the coordinator
broadcast Hello to all clients
```

Replace `4` with the actual connected client's file descriptor. The directed message appears only on the selected connection; the broadcast is sent to every connected client.

This demonstrates concurrent TCP connections, receive framing, and bidirectional messaging. It does **not** submit or execute distributed jobs yet. Earlier development verified two concurrent Netcat clients; the commands above describe the current code's intended smoke test, not a new automated test result for this commit.

## Roadmap

The long-term goal is to build a self-hosted distributed compute platform capable of coordinating heterogeneous compute nodes and managing the complete workload lifecycle.

| Phase | Scope | Status |
| :--- | :--- | :--- |
| 01 — Networking foundation | TCP sockets, concurrent clients, message framing, console messaging | **Implemented** |
| 02 — Coordination primitives | Protocol parser, roles, worker registry, FIFO job manager | **Implemented; integration pending** |
| 03 — End-to-end job execution | Role-based message routing, job submission and assignment, worker executable, results returned to clients | **Next** |
| 04 — Multi-host deployment | Raspberry Pi coordinator, configurable bind address, authorized LAN/overlay clients, Linux GPU worker | **Planned** |
| 05 — Resource-aware scheduling | Hardware discovery, CPU/GPU capacity, memory/VRAM requirements, priorities, load balancing | **Planned** |
| 06 — Reliability and security | Heartbeat expiry, worker disconnect recovery, requeue/retry, persistent job state, authenticated transport | **Planned** |
| 07 — Data plane and observability | Dedicated transfers, shared NAS, checksums, resumability, job logs, metrics, and workload status | **Planned** |

### Capabilities envisioned for the completed engine

| Capability | Target behavior |
| :--- | :--- |
| Dynamic worker discovery | Register worker nodes on demand and maintain a live inventory of machine capabilities. |
| Heterogeneous compute | Route jobs to available CPU or GPU workers across supported operating systems and hardware. |
| Intelligent scheduling | Consider job requirements, available memory, worker availability, and job priorities before assignment. |
| Job lifecycle | Submit, queue, assign, execute, track, and retrieve results through a client-facing interface. |
| Fault tolerance | Detect stale heartbeats and disconnected workers, recover interrupted work, and prevent inconsistent assignments. |
| Large-file workflows | Keep model weights, datasets, and output artifacts off the control channel using shared storage or a dedicated transfer gateway. |
| Secure access | Authenticate clients and workers, authorize workload actions, and restrict access to trusted network participants. |
| Extensibility | Support additional worker nodes, workload executors, scheduling policies, and future monitoring interfaces. |

Potential workloads include machine-learning inference, experiments, data-processing tasks, and general CPU/GPU batch computation. Specific supported workload formats and execution backends will be determined during worker development.

### Current engineering priorities

1. Connect the message parser, role registration, worker manager, and job manager to the server's receive loop.
2. Implement command-specific validation and role-based authorization.
3. Add job submission acknowledgment and a scheduler that coordinates worker reservation with job assignment.
4. Create a separate worker application that receives an assignment, executes a supported task, and reports its result.
5. Return job status and results to the submitting client, including disconnect and error handling.
6. Add protocol, concurrency, lifecycle, and multi-host integration tests before remote deployment.

### Known limitations

- The current server listens only on `127.0.0.1`; it does not accept direct LAN or overlay-network connections.
- Worker registration, heartbeats, and job lifecycle operations exist as methods but are not yet called from network command routing.
- The queue is in-memory and volatile. There is no persistent scheduler, retry mechanism, job cancellation, worker executor, or automatic failure recovery.
- Socket error handling needs further hardening: interrupted reads/writes and negative receive results must be handled consistently; failed outbound sends should not terminate the console thread.
- The Makefile currently tracks networking headers for rebuilds; dependency tracking should be extended to cover the other header directories.
- Automated tests, secure transport, identity management, and production workload isolation remain to be developed.

## Development timeline

The project was initiated on **December 3, 2026**. The following milestones are taken from the repository's [commit history](https://github.com/SandeepSawhney2015/distributed-compute-engine/commits/main/) (25 commits as of the December 21 checkpoint). Dates follow the grouping displayed by GitHub; adjacent local-time commit dates may differ.

| Date (2026) | Milestone | Evidence |
| :--- | :--- | :--- |
| **Dec 03** | Initialized the repository and built the foundational socket class, TCP socket creation, binding, listening, and accepted-client connection handling. | [2021dca](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/2021dcadbef212e96fa6fe366ab397a9afb2a668) · [42f2887](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/42f2887e219c7b53172988a946f20812dd992fef) · [afe7600](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/afe76006e55ea8bf46a41a4141d1329c9c44c163) · [e00c681](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/e00c6816fea9d6960ef3c8c341f732a78fe27892) |
| **Dec 04** | Established bidirectional TCP communication between the server and a single client. | [34e0bca](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/34e0bcaae36b0257ea76b3b1efd7968cde9d7764) |
| **Dec 06** | Introduced per-client threading, a temporary echo-server design, mutex-protected client management, a dedicated console manager, and directed/broadcast messaging. Demonstrated simultaneous client communications. | [e17e24c](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/e17e24cdefb37040c14ebcdec5e826bad966bf11) · [c04bc22](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/c04bc229942f13005368903b794afaed06fb1232) · [ff53cda](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/ff53cdad3c108e7fb0eb01f861d133571cf19217) · [87aaddb](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/87aaddbc261dc731a85655bd7cefcdea7c22e281) |
| **Dec 17** | Implemented `sendAll()`, synchronized complete-message transmission, buffered partial reads, newline framing, and message-size limits. | [993573b](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/993573b67e5ca037487d21642dfc77d5c331c349) · [5f9bde4](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/5f9bde412b922b90a829f31f9f603d1e9e80c53a) · [2469247](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/246924707698831dcf56b505329de14de35b13b9) |
| **Dec 19** | Refined socket/server error handling, added protocol command types and payload parsing, and introduced client role management. | [5c02246](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/5c022462fcd90211c93ee642832f959a377b1101) · [57c7c5d](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/57c7c5d1e04c80d02cf68001892449e41432ddbf) · [7bb802f](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/7bb802fa4e45abff9ca164edc5aaf680046d020c) · [e29bddb](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/e29bddbc9761a7be7220d53156a270eedd453122) |
| **Dec 20** | Developed the worker registry with registration, removal, heartbeat tracking, busy-state management, available-worker snapshots, and optional worker lookup. | [365825d](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/365825dc4c058648868ae096d19ef30d069f3b38) · [4ad7fe5](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/4ad7fe5f9e902dfd882d35049213f04e4e67a7ff) · [8da6ee1](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/8da6ee118189cc3c1bc22196ceda7592b31b9901) |
| **Dec 21** | Added job metadata and lifecycle definitions, then implemented the mutex-protected FIFO queue, job lookup, worker assignment, completion, failure, and result storage. | [4bb4525](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/4bb4525948a5666ef8924bf3d7a2e310830de15f) · [4ff8fae](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/4ff8fae745f294da9a6eae1ff3f1e9c37750def4) · [a7c5203](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/a7c5203fd3021b4febb81b8f66916c1bb75a333e) |

<details>
<summary>Additional intermediate commits</summary>

- Dec 03 — [4cfb195](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/4cfb1958d8861336056a6272e62711af0ad39509): initial networking class.
- Dec 06 — [54d29f7](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/54d29f7468610224a6a5bc62c731e44182cad382): interim echo-server implementation.
- Dec 20 — [a7e53e3](https://github.com/SandeepSawhney2015/distributed-compute-engine/commit/a7e53e3d2e65bb1187d0c56dbbc69bddd12b6a61): worker lookup by file descriptor.

</details>

---

## Author

**Sandeep Sawhney**  
Computer Engineering · University of Michigan

[GitHub](https://github.com/SandeepSawhney2015) · [Project repository](https://github.com/SandeepSawhney2015/distributed-compute-engine) · [Commit history](https://github.com/SandeepSawhney2015/distributed-compute-engine/commits/main/)

Developed as a hands-on exploration of distributed computing, networking, concurrency, systems architecture, and heterogeneous workload orchestration.
