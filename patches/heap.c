#include "patches.h"

// The game keeps the models, files and objects a scene loads in one heap, 0x1A0000 bytes at 0x80140000 (its heaps end
// at 0x802E0000, made for 4 MB without the Expansion Pak), and a minigame that fills it stops at the load it has no room
// for. High Detail's character models (src/game/character_models.cpp) are bigger than the low ones a minigame names, by
// 10 to 20 KB a character, and each takes that twice, as the file read and as the model built from it: Tipsy Tourney with
// Mario, Peach, Donkey Kong and Yoshi filled the heap to 9 KB at its largest free block and stopped on a white screen,
// where Original left 114 KB.
//
// So the heap carries on in the top 1 MB of the 8 the runtime gives the game, at 0x80700000 (below it, each frame's
// display list, us.toml's hook at 0x8002FA28): a free block linked after the heap's own, which an allocation reaches
// only when no block in the heap's 0x1A0000 bytes fits, so a scene that fits there is laid out as before. The heap's
// blocks are a list in address order, and HuMemMemoryFree joins a block with its neighbour in the list that is free and
// further on, adding the neighbour's size to its own without asking whether the two touch, so a block of 16 bytes that
// is never free stands between the heap's last block and the new one: the last block's neighbour is never free.

#define HEAP_CONSTANT 0xA5
#define MORE_RAM 0x80700000
#define MORE_SIZE 0x100000

extern HeapNode* perm_heap_addr;
void* HuMemHeapInit(void* ptr, u32 size);

// @recomp The permanent heap, and past its end 1 MB more, apart.
RECOMP_PATCH HeapNode* HuMemHeapInitPerm(void* ptr, u32 size) {
    HeapNode* heap = (HeapNode*)HuMemHeapInit(ptr, size);
    HeapNode* wall = (HeapNode*)MORE_RAM;
    HeapNode* more = (HeapNode*)(MORE_RAM + sizeof(HeapNode));

    wall->size = sizeof(HeapNode);
    wall->heap_constant = HEAP_CONSTANT;
    wall->active = TRUE;
    more->size = MORE_SIZE - sizeof(HeapNode);
    more->heap_constant = HEAP_CONSTANT;
    more->active = FALSE;

    heap->next = wall;
    wall->prev = heap;
    wall->next = more;
    more->prev = wall;
    more->next = heap;
    heap->prev = more;

    perm_heap_addr = heap;
    return heap;
}
