#ifndef MEMORY_HPP
#define MEMORY_HPP

// Two-level cache model (tag directory only, no data is stored).
//   CacheLevel - one level: a table of Lines, Table[Set][Way]
//   Memory     - the hierarchy: L1 + L2 + main memory access time
//
// All size parameters are log2, exactly as given on the command line.
// Unfinished work is marked TODO(ory) or TODO(roman).

// One cell of the table: the state of a single cached block.
struct Line {
    bool Valid = false;           // false = empty cell
    bool Dirty = false;           // true = newer than the copy one level below
    unsigned long Tag = 0;
    unsigned long LastUsed = 0;   // LRU timestamp, taken from CacheLevel::Tick
};

class CacheLevel {
public:
    int CacheSize;                // log2(cache size in bytes)
    int OffsetBits;               // log2(block size in bytes) = offset bits in the address
    int SetBits;                  // log2(# of sets)
    int WaysBits;                 // log2(# of ways); 0 = direct mapped
    int AccessTime;               // in cycles
    Line** Table;                 // Table[Set][Way]
    int Accesses;                 // L1->L2 writebacks must NOT be counted here
    int Misses;
    unsigned long Tick;           // LRU counter: LastUsed = ++Tick on every use

    CacheLevel(int CacheSize, int OffsetBits, int Assoc, int AccessTime);
    ~CacheLevel();

    // Split an address into its set index and its tag.
    unsigned long SetOf(unsigned long Address) const;
    unsigned long TagOf(unsigned long Address) const;

    // Returns the line holding Address, or nullptr on a miss.
    // Search only: does not change LRU, Dirty or the counters.
    Line* IsFound(unsigned long Address);

    // TODO(ory): pick the cell for a new block in the set of Address:
    // an empty way if there is one, otherwise the way with the smallest LastUsed.
    // Only picks, does not change anything.
    Line& ChooseVictim(unsigned long Address);

    // TODO(ory): rebuild the block address from its set and tag (inverse of
    // SetOf/TagOf). Needed because the same block has a different set and tag
    // in the other level.
    unsigned long AddressOf(unsigned long Set, unsigned long Tag) const;

    // TODO(roman): write a new block into Cell: valid, clean, new tag,
    // and LastUsed = ++Tick.
    void PlaceBlock(Line& Cell, unsigned long Tag);
};

class Memory {
public:
    bool WriteAllocate;           // true = Write Allocate, false = No Write Allocate
    int MemTime;                  // main memory access time, in cycles
    CacheLevel L1, L2;

    Memory(int OffsetBits, bool WriteAllocate, int MemTime,
           int L1Size, int L2Size,
           int L1Assoc, int L2Assoc,
           int L1AccessTime, int L2AccessTime);

    // One access from the trace. IsWrite: true for 'w', false for 'r'.
    void Access(unsigned long Address, bool IsWrite);

    // TODO(ory): called after an L1 miss; on return the block is in L1 and L2.
    //   1. Not in L2: choose a victim in L2, EvictFromL2 if valid, PlaceBlock.
    //   2. Choose a victim in L1, EvictFromL1 if valid, PlaceBlock.
    // L2 must be handled first, its eviction can free a cell in L1.
    // Does not touch Accesses/Misses.
    void FetchFromRam(unsigned long Address);

    // TODO(ory): inclusion - a block leaving L2 must also leave L1.
    void EvictFromL2(Line& Victim, unsigned long Set);

    // TODO(roman): write back - if Victim is dirty, mark its copy in L2 dirty
    // and refresh that copy's LRU (LastUsed = ++L2.Tick).
    // Does not touch Accesses/Misses.
    void EvictFromL1(Line& Victim, unsigned long Set);

    double L1MissRate();          // TODO(ory): L1 misses / total accesses
    double L2MissRate();          // TODO(ory): L2 misses / L2 accesses (= L1 misses)
    double AverageAccessTime();   // TODO(roman): total cycles / total accesses
                                  //   per access: L1 hit  -> t_L1
                                  //               L2 hit  -> t_L1 + t_L2
                                  //               L2 miss -> t_L1 + t_L2 + t_mem
};

// ---------------------------------------------------------------------------
// CacheLevel
// ---------------------------------------------------------------------------

// sets = cache size (bytes) / (block size (bytes) * ways)
// everything is stored in bits (log2), so the division becomes subtraction:
// SetBits = log2(sets) = size - block - assoc
// full counts are needed only for allocation/loops: count = 1 << bits
inline CacheLevel::CacheLevel(int CacheSize, int OffsetBits, int Assoc, int AccessTime)
    : CacheSize(CacheSize), OffsetBits(OffsetBits),
      SetBits(CacheSize - OffsetBits - Assoc),
      WaysBits(Assoc),
      AccessTime(AccessTime),
      Accesses(0), Misses(0), Tick(0)
{
    Table = new Line*[1 << SetBits];          // array of rows
    for (int Set = 0; Set < (1 << SetBits); Set++)
        Table[Set] = new Line[1 << WaysBits]; // each row = one set
}

inline CacheLevel::~CacheLevel()
{
    // free in reverse order: rows first, then the array of rows
    for (int Set = 0; Set < (1 << SetBits); Set++)
        delete[] Table[Set];
    delete[] Table;
}

inline unsigned long CacheLevel::SetOf(unsigned long Address) const
{
    // drop the offset, then use a mask to keep only the lower set bits
    return (Address >> OffsetBits) & ((1UL << SetBits) - 1);
}

inline unsigned long CacheLevel::TagOf(unsigned long Address) const
{
    return Address >> (OffsetBits + SetBits);
}

inline Line* CacheLevel::IsFound(unsigned long Address)
{
    unsigned long Set = SetOf(Address);
    unsigned long Tag = TagOf(Address);
    // the address selects the set; the block may be in any way of that set
    for (int Way = 0; Way < (1 << WaysBits); Way++) {
        Line& Cell = Table[Set][Way];
        if (Cell.Valid && Cell.Tag == Tag)
            return &Cell;
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Memory
// ---------------------------------------------------------------------------

// L1, L2 are members without a default constructor, so they MUST be built
// here in the initializer list (not inside the {} body).
inline Memory::Memory(int OffsetBits, bool WriteAllocate, int MemTime,
                      int L1Size, int L2Size,
                      int L1Assoc, int L2Assoc,
                      int L1AccessTime, int L2AccessTime)
    : WriteAllocate(WriteAllocate),
      MemTime(MemTime),
      L1(L1Size, OffsetBits, L1Assoc, L1AccessTime),
      L2(L2Size, OffsetBits, L2Assoc, L2AccessTime)
{
}

inline void Memory::Access(unsigned long Address, bool IsWrite)
{
    (void)IsWrite;  // not used yet; remove when the write path is implemented

    L1.Accesses++;
    Line* InL1 = L1.IsFound(Address);
    if (InL1) {
        InL1->LastUsed = ++L1.Tick;   // LRU: most recently used
        // TODO(roman): on a write, mark the line in L1 dirty
        return;
    }
    L1.Misses++;

    L2.Accesses++;                    // only L1 misses get here
    Line* InL2 = L2.IsFound(Address);
    if (InL2)
        InL2->LastUsed = ++L2.Tick;
    else
        L2.Misses++;

    // TODO(roman): write with No Write Allocate - do not bring the block to L1.
    //              If it is in L2 mark it dirty there, then return.
    // TODO(ory):   call FetchFromRam(Address)
    // TODO(roman): write with Write Allocate - after the fetch, mark the line
    //              in L1 dirty
}

#endif
