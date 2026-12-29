#include "prism/filereader.h"

#include <string.h>

#include "prism/memoryhandler.h"

namespace prism {

	typedef struct {
		Buffer b;
		BufferPointer p;

		int mIsOver;
	} MugenSpriteFileBufferReaderData;

	static void initBufferReader(FileReader* tReader, const char* tPath) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)allocMemory(sizeof(MugenSpriteFileBufferReaderData));
		data->b = fileToBuffer(tPath);
		data->p = getBufferPointer(data->b);
		data->mIsOver = 0;
		tReader->mData = data;
	}

	static void deleteBufferReader(FileReader* tReader) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		freeBuffer(data->b);
		freeMemory(data);
	}

	static void readBufferReader(FileReader* tReader, void* tDst, uint32_t tSize) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		readFromBufferPointer(tDst, &data->p, tSize);
	}

	static void seekBufferReader(FileReader* tReader, uint32_t tPosition) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		data->p = ((char*)data->b.mData) + tPosition;

		if (data->p >= ((char*)data->b.mData) + data->b.mLength) {
			tReader->mSetOver(tReader);
		}
	}

	static Buffer readBufferReaderBuffer(FileReader* tReader, uint32_t tSize) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		return makeBuffer(data->p, tSize);
	}

	static uint32_t getCurrentBufferReaderOffset(FileReader* tReader) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		return (uint32_t)(data->p - ((char*)data->b.mData));
	}

	static void setBufferReaderOver(FileReader* tReader) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		data->p = NULL;
		data->mIsOver = 1;
	}

	static int isBufferReaderOver(FileReader* tReader) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)tReader->mData;
		return data->mIsOver;
	}

	FileReader getBufferFileReader() {
		FileReader ret;
		ret.mType = FILE_READER_TYPE_BUFFER;
		ret.mInit = initBufferReader;
		ret.mRead = readBufferReader;
		ret.mReadBufferReadOnly = readBufferReaderBuffer;
		ret.mSeek = seekBufferReader;
		ret.mGetCurrentOffset = getCurrentBufferReaderOffset;
		ret.mDelete = deleteBufferReader;
		ret.mSetOver = setBufferReaderOver;
		ret.mIsOver = isBufferReaderOver;
		return ret;
	}

	// Legge a pezzi grandi e tiene l'ultimo da parte. Chi carica le immagini torna indietro di continuo: con la sola libreria C,
	// sulla Vita ogni spostamento faceva rileggere 128 KB.
	static const uint32_t PEZZO = 256 * 1024;

	typedef struct {
		FileHandler mFile;
		uint32_t mFileSize;
		int mIsOver;
		uint32_t mPosizione;		// dove crede di essere chi legge
		uint32_t mPosizioneVera;	// dove si trova davvero il file
		uint32_t mInizioPezzo, mLunghezzaPezzo;
		char* mPezzo;
	} MugenSpriteFileFileReaderData;

	static void initFileReader(FileReader* tReader, const char* tPath) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)allocMemory(sizeof(MugenSpriteFileFileReaderData));
		data->mFile = fileOpen(tPath, O_RDONLY);
		data->mFileSize = uint32_t(fileTotal(data->mFile));
		data->mIsOver = 0;
		data->mPosizione = data->mPosizioneVera = 0;
		data->mInizioPezzo = data->mLunghezzaPezzo = 0;
		data->mPezzo = (char*)allocMemory(PEZZO);
		tReader->mData = data;
	}

	static uint32_t leggiDavvero(MugenSpriteFileFileReaderData* tDati, void* tDst, uint32_t tSize) {
		if (tDati->mPosizioneVera != tDati->mPosizione) fileSeek(tDati->mFile, tDati->mPosizione, SEEK_SET);
		const uint32_t letti = uint32_t(fileRead(tDati->mFile, tDst, tSize));
		tDati->mPosizioneVera = tDati->mPosizione + letti;
		return letti;
	}

	static void deleteFileReader(FileReader* tReader) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)tReader->mData;
		fileClose(data->mFile);
		freeMemory(data->mPezzo);
		freeMemory(data);
	}

	static void readFileReader(FileReader* tReader, void* tDst, uint32_t tSize) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)tReader->mData;

		char* dst = (char*)tDst;
		while (tSize && data->mPosizione < data->mFileSize) {
			const uint32_t dentro = data->mPosizione - data->mInizioPezzo;
			if (data->mPosizione >= data->mInizioPezzo && dentro < data->mLunghezzaPezzo) {
				const uint32_t quanti = tSize < data->mLunghezzaPezzo - dentro ? tSize : data->mLunghezzaPezzo - dentro;
				memcpy(dst, data->mPezzo + dentro, quanti);
				dst += quanti; tSize -= quanti; data->mPosizione += quanti;
			}
			else if (tSize >= PEZZO) {
				const uint32_t letti = leggiDavvero(data, dst, tSize);
				if (!letti) return;
				dst += letti; tSize -= letti; data->mPosizione += letti;
			}
			else {
				data->mInizioPezzo = data->mPosizione;
				data->mLunghezzaPezzo = leggiDavvero(data, data->mPezzo, PEZZO);
				if (!data->mLunghezzaPezzo) return;
			}
		}
	}

	static void seekFileReader(FileReader* tReader, uint32_t tPosition) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)tReader->mData;

		data->mPosizione = tPosition;
		if (tPosition >= data->mFileSize) {
			tReader->mSetOver(tReader);
		}
	}

	static Buffer readFileReaderBuffer(FileReader* tReader, uint32_t tSize) {
		(void)tReader;
		uint32_t originalPosition = tReader->mGetCurrentOffset(tReader);
		char* dst = (char*)allocMemory(tSize + 10);
		tReader->mRead(tReader, dst, tSize);

		tReader->mSeek(tReader, originalPosition);

		return makeBufferOwned(dst, tSize);
	}

	static uint32_t getCurrentFileReaderOffset(FileReader* tReader) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)tReader->mData;

		return data->mPosizione;
	}

	static void setFileReaderOver(FileReader* tReader) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)tReader->mData;
		data->mIsOver = 1;
	}

	static int isFileReaderOver(FileReader* tReader) {
		MugenSpriteFileFileReaderData* data = (MugenSpriteFileFileReaderData*)tReader->mData;
		return data->mIsOver;
	}

	FileReader getFileFileReader() {
		FileReader ret;
		ret.mType = FILE_READER_TYPE_FILE;
		ret.mInit = initFileReader;
		ret.mRead = readFileReader;
		ret.mReadBufferReadOnly = readFileReaderBuffer;
		ret.mSeek = seekFileReader;
		ret.mGetCurrentOffset = getCurrentFileReaderOffset;
		ret.mDelete = deleteFileReader;
		ret.mSetOver = setFileReaderOver;
		ret.mIsOver = isFileReaderOver;
		return ret;
	}

	void initBufferFileReaderReadOnlyBuffer(FileReader* tReader, const Buffer& tBuffer) {
		MugenSpriteFileBufferReaderData* data = (MugenSpriteFileBufferReaderData*)allocMemory(sizeof(MugenSpriteFileBufferReaderData));
		data->b = tBuffer;
		data->p = getBufferPointer(data->b);
		data->mIsOver = 0;
		tReader->mData = data;
	}

}