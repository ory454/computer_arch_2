# Cache Simulator - Computer Architecture HW2

A simulator of a two-level cache (L1 and L2). The program gets a configuration and a trace of memory accesses, and prints the miss rate of each level and the average access time.

**Status:** the code compiles, but the output is not correct yet. Search the code for `TODO(roman)` to see everything Roman needs to do, and for `TODO(ory)` to see what Ory still has to finish.

## Architecture

![Architecture](docs/architecture.png)

- **`Line`**: one cell of the table, the state of a single block.
- **`CacheLevel`**: one level. Holds a table `Table[Set][Way]` and knows how to search it.
- **`Memory`**: connects L1, L2 and the main memory time, and handles a complete access.
- **`main`**: reads the input, runs `Memory` and prints the result.

The data itself is not stored, because only hits and misses matter.

## UML

```mermaid
classDiagram
    class Memory {
        +bool WriteAllocate
        +int MemTime
        +CacheLevel L1
        +CacheLevel L2
        +Access(Address, IsWrite) PARTIAL
        +FetchFromRam(Address) TODO ory
        +EvictFromL2(Victim, Set) TODO ory
        +L1MissRate() TODO ory
        +L2MissRate() TODO ory
        +EvictFromL1(Victim, Set) TODO roman
        +AverageAccessTime() TODO roman
    }
    class CacheLevel {
        +int CacheSize
        +int OffsetBits
        +int SetBits
        +int WaysBits
        +int AccessTime
        +Line** Table
        +int Accesses
        +int Misses
        +unsigned long Tick
        +SetOf(Address) DONE
        +TagOf(Address) DONE
        +IsFound(Address) DONE
        +ChooseVictim(Address) TODO ory
        +AddressOf(Set, Tag) TODO ory
        +PlaceBlock(Cell, Tag) TODO roman
    }
    class Line {
        +bool Valid
        +bool Dirty
        +unsigned long Tag
        +unsigned long LastUsed
    }
    Memory *-- "2" CacheLevel : L1, L2
    CacheLevel *-- "sets x ways" Line : Table
```

## What already works

You can assume these work and build on top of them:

| What | Notes |
|---|---|
| Constructors and destructors of `CacheLevel` and `Memory` | The table is allocated once, and all lines start empty |
| `SetOf`, `TagOf` | Split an address into set and tag, separately for each level |
| `IsFound` | Returns a pointer to the line, or `nullptr` on a miss. Only searches, changes nothing |
| `Access` (partial) | Counts accesses and misses, and updates LRU on a hit |

## Roman: what you need to implement

Write the functions in `cacheSim.cpp`. The declarations and explanations are in `memory.hpp`.

1. **`CacheLevel::PlaceBlock`**: writes a new block into a cell. Sets `Valid`, clears `Dirty`, stores the tag and sets `LastUsed = ++Tick`.
2. **`Memory::EvictFromL1`**: implements write back. If the block leaving L1 is dirty, mark its copy in L2 as dirty **and update its LRU there**. Do not change the counters. Uses Ory's `AddressOf`.
3. **The write part of `Access`** (in `memory.hpp`), when `IsWrite` is true:
   - L1 hit: mark the line dirty in L1.
   - Miss with Write Allocate: after the block is fetched, mark it dirty in L1.
   - Miss with No Write Allocate: do not fetch the block. If it is in L2, mark it dirty there.
4. **`Memory::AverageAccessTime`**: total cycles divided by the number of accesses. Can be computed from the counters `Accesses` and `Misses` and the times `AccessTime` and `MemTime`.
5. **`main`**: create a `Memory` from the arguments, call `Access` for every line, fill in the three output values and remove the DEBUG prints.

`PlaceBlock`, `AverageAccessTime` and most of `main` do not depend on missing code, so they are a good place to start.

## Ory: what I have not done yet

1. **`ChooseVictim`**: picks a cell for a new block. An empty cell first, otherwise the least recently used line.
2. **`AddressOf`**: rebuilds the block address from its set and tag.
3. **`FetchFromRam`**: brings in a block after an L1 miss, into L2 first and then L1. If the block is already in L2, it is only brought to L1.
4. **`EvictFromL2`**: keeps inclusion. A block that leaves L2 is also removed from L1.
5. **The call to `FetchFromRam` inside `Access`**.
6. **`L1MissRate`, `L2MissRate`**, including the division by zero case.

## Rules we agreed on

- Only `Access` changes `Accesses` and `Misses`. A writeback is not counted.
- Every use of a line, read or write, sets `LastUsed = ++Tick` with the `Tick` of that level.
- **A writeback from L1 updates the LRU of L2.** The assignment does not say so, but example 3 only gives the expected output this way.
- Handle L2 first and only then L1, because an eviction from L2 can free a cell in L1.
- The same block has a different set and tag in each level, so use the full address to move between levels.
- Naming: every word starts with a capital letter, for example `ChooseVictim`.
- All sizes are log2, as on the command line.

## Build and run

```bash
make
./cacheSim examples/example1_trace --mem-cyc 100 --bsize 3 --wr-alloc 1 --l1-size 4 --l1-assoc 1 --l1-cyc 1 --l2-size 6 --l2-assoc 0 --l2-cyc 5
```

Expected output, once everything is implemented:

```
L1miss=0.857 L2miss=0.917 AccTimeAvg=83.857
```

The `examples` folder has three examples, each with a command, a trace and the expected output. They all use `wr-alloc 1`, so No Write Allocate has to be tested with an example solved by hand.

## Before submitting (30.12.2026, 23:55)

- Submit only `cacheSim.cpp`, `memory.hpp` and `makefile`. At most two source files are allowed, so do not add another one.
- Check that the code compiles and runs on the course virtual machine.
- Pack it as `hw2_ID1_ID2.tar.gz`.
