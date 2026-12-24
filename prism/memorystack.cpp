#include "prism/memorystack.h"

#include <stdio.h>

#include <prism/memoryhandler.h>

namespace prism {

	MemoryStack createMemoryStack(uint32_t tSize)
	{
		MemoryStack ret;
		ret.mAddress = allocMemory(tSize);
		ret.mSize = tSize;
		ret.mOffset = 0;
		ret.mAmount = 0;
		return ret;
	}

	void destroyMemoryStack(MemoryStack* tStack)
	{
		freeMemory(tStack->mAddress);
	}

	// Prima il blocco veniva accorciato con realloc, che pero' puo' spostarlo: tutti gli indirizzi gia' dati
	// ai personaggi diventerebbero sbagliati. Il blocco resta dov'e' e vale come pieno.
	void resizeMemoryStackToCurrentSize(MemoryStack* tStack) {
		tStack->mSize = tStack->mOffset;
	}

	void* allocMemoryOnMemoryStack(MemoryStack* tStack, uint32_t tSize)
	{
		void* ret = (void*)((uintptr_t)tStack->mAddress + tStack->mOffset);
		const auto padding = (8 - (tSize % 8)) % 8;
		tStack->mOffset += tSize + padding;

		tStack->mAmount++;
		return ret;
	}

	int canFitOnMemoryStack(MemoryStack* tStack, uint32_t tSize)
	{
		const auto padding = (8 - (tSize % 8)) % 8;
		return (tStack->mOffset + tSize + padding) <= tStack->mSize;
	}

}