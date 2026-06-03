# Producer-Consumer Synchronization

Producer-Consumer Synchronization is a C-based operating-systems project that implements the bounded-buffer producer-consumer problem using System V shared memory and semaphores. The project coordinates separate producer and consumer processes, protects the shared buffer with a mutex semaphore, and uses counting semaphores to track empty and full buffer slots.

## Preview

![Build terminal](public/images/projects/producer-consumer-synchronization/os-sync-terminal-build.png)

The project builds two executables: `producer.out` and `consumer.out`.

![Producer terminal](public/images/projects/producer-consumer-synchronization/os-sync-terminal-producer.png)

The producer creates or attaches to the shared buffer, receives the buffer size, and produces items at the selected rate.

![Consumer terminal](public/images/projects/producer-consumer-synchronization/os-sync-terminal-consumer.png)

The consumer attaches to the same shared buffer and consumes items according to the selected consumption rate.

![IPC status terminal](public/images/projects/producer-consumer-synchronization/os-sync-terminal-ipc-status.png)

The IPC status output shows shared-memory and semaphore cleanup after termination.

![Source and cleanup terminal](public/images/projects/producer-consumer-synchronization/os-sync-terminal-source-and-cleanup.png)

The package includes a cleanup target for removing the System V IPC resources used by the project.

## Main Features

* C implementation of the producer-consumer synchronization problem
* Bounded shared buffer stored in System V shared memory
* System V semaphore operations for synchronization
* Mutex semaphore for critical-section protection
* Empty/full counting semaphores for bounded-buffer coordination
* Separate producer and consumer executables
* Configurable production and consumption rates
* Signal handling for detaching and cleaning IPC resources

## Synchronization Model

| Resource | Role in the project |
|---|---|
| Shared memory | Stores the bounded buffer shared by producer and consumer processes |
| Mutex semaphore | Protects the critical section around shared-buffer updates |
| Empty semaphore | Counts available empty buffer slots |
| Full semaphore | Counts occupied buffer slots ready for consumption |
| Signal handler | Detaches or removes IPC resources when a process is interrupted |


## Technical Overview

| File | Purpose |
|---|---|
| `producer.c` | Creates/attaches the shared buffer, produces items, and updates semaphore counts |
| `consumer.c` | Attaches to the shared buffer, consumes items, and updates semaphore counts |
| `headers.h` | Shared buffer definition and System V semaphore helper functions |
| `Makefile` | Builds the producer and consumer executables |


The producer initializes the shared buffer, sets the user-selected buffer size, and produces items when an empty slot is available. The consumer waits for full slots, consumes items, and releases empty slots back to the producer. Both processes use the mutex semaphore before modifying the shared buffer state.

## Running the Project

| Executable | Example command | Meaning |
|---|---|---|
| Producer | `./producer.out 2` | Produces two items per second, then asks for buffer size |
| Consumer | `./consumer.out 1` | Consumes one item per second |


Build the project on Linux:

```bash
make
```

Run the producer in one terminal:

```bash
./producer.out 2
```

Run the consumer in another terminal:

```bash
./consumer.out 1
```

The producer asks for the number of buffer segments:

```text
Enter number of segments in the shared buffer [1-100]:
```

To remove compiled executables:

```bash
make clean
```

To remove the System V IPC resources used by the project:

```bash
make clean-ipc
```

## Limitations

This is a course-level operating-systems synchronization project. It focuses on shared memory, semaphores, bounded-buffer coordination, and process cleanup rather than being a production IPC framework.
