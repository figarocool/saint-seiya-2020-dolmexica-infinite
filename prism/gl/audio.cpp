// Audio unico per PC e Vita: un piccolo mixer che somma musica ed effetti.
// Su PC l'uscita e' SDL, sulla Vita e' la porta audio di sistema.
#include "prism/sound.h"
#include "prism/soundeffect.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef VITA
#include <psp2/audioout.h>
#include <psp2/avconfig.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>
#else
#include <SDL.h>
#endif

#include "prism/file.h"
#include "prism/log.h"

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "terze/dr_mp3.h"
#define DR_WAV_IMPLEMENTATION
#define DR_WAV_NO_STDIO
#include "terze/dr_wav.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "terze/stb_vorbis.c"
#undef L
#undef C
#undef R

namespace prism {

	static const int FREQUENZA_USCITA = 48000;
	static const int CANALI_FISSI = 128;		// canali scelti dai personaggi
	static const int CANALI_LIBERI = 32;	// canali assegnati da soli, come WavChannels di MUGEN
	static const int CANALI_TOTALI = CANALI_FISSI + CANALI_LIBERI;

	// File della musica. Su Vita si usano le chiamate dirette della console: il filo audio legge e chiude il file
	// mentre il gioco ne apre altri, e le due cose insieme nella libreria C facevano fallire le aperture.
#ifdef VITA
	typedef SceUID FileMusica;
	static const FileMusica NESSUN_FILE = -1;
	static FileMusica apriMusica(const char* tPath) {
		char percorso[1024];
		getFullPath(percorso, tPath);
		const SceUID f = sceIoOpen(percorso, SCE_O_RDONLY, 0);
		return f < 0 ? NESSUN_FILE : f;
	}
	static size_t leggiDa(FileMusica f, void* tDove, size_t tQuanti) { const int n = sceIoRead(f, tDove, tQuanti); return n < 0 ? 0 : n; }
	static void spostaIn(FileMusica f, int64_t tScarto, int tDa) { sceIoLseek(f, tScarto, tDa == SEEK_SET ? SCE_SEEK_SET : tDa == SEEK_CUR ? SCE_SEEK_CUR : SCE_SEEK_END); }
	static int64_t puntoIn(FileMusica f) { return sceIoLseek(f, 0, SCE_SEEK_CUR); }
	static void chiudiFileMusica(FileMusica f) { sceIoClose(f); }
#else
	typedef FileHandler FileMusica;
	static const FileMusica NESSUN_FILE = FILEHND_INVALID;
	static FileMusica apriMusica(const char* tPath) { return fileOpen(tPath, O_RDONLY); }
	static size_t leggiDa(FileMusica f, void* tDove, size_t tQuanti) { return fileRead(f, tDove, tQuanti); }
	static void spostaIn(FileMusica f, int64_t tScarto, int tDa) { fileSeek(f, tScarto, tDa); }
	static int64_t puntoIn(FileMusica f) { return fileTell(f); }
	static void chiudiFileMusica(FileMusica f) { fileClose(f); }
#endif

	// Un effetto sonoro resta in memoria com'e' nel file (8 o 16 bit), per occupare poco spazio.
	struct Effetto {
		std::vector<uint8_t> mDati;
		int mBit = 16;
		int mCanali = 1;
		int mFrequenza = 44100;
		uint32_t mQuadri = 0;
	};

	struct Voce {
		const Effetto* mEffetto = nullptr;
		int mID = -1;
		double mPosizione = 0;
		double mPasso = 1;
		float mVolume = 1;
		float mLato = 0;
		bool mRipeti = false;
	};

	enum TipoMusica { NESSUNA, MUSICA_MP3, MUSICA_OGG, MUSICA_WAV };

	struct Musica {
		TipoMusica mTipo = NESSUNA;
		void* mFile = nullptr;		// file intero in memoria (OGG e WAV)
		FileMusica mAperto = NESSUN_FILE;	// file letto a pezzi (MP3)
		drmp3 mMp3;
		drwav mWav;
		stb_vorbis* mOgg = nullptr;
		int mCanali = 2;
		int mFrequenza = 44100;
		bool mRipeti = false;
		bool mInPausa = false;
		uint64_t mQuadriSuonati = 0;
		// pezzo gia' decodificato, sempre stereo
		int16_t mPezzo[1152 * 2];
		int mQuadriPezzo = 0;
		double mPosizione = 0;
		int16_t mUltimo[2] = { 0, 0 };
	};

	static struct {
		std::recursive_mutex mBlocco;
		std::map<int, Effetto> mEffetti;
		int mProssimoID = 1;
		Voce mVoci[CANALI_TOTALI];
		Musica mMusica;
		float mVolumeMusica = 1;
		float mLatoMusica = 0;
		float mVolumeEffetti = 1;
		bool mAttivo = false;
#ifdef VITA
		int mPorta = -1;
		SceUID mFilo = -1;
#else
		SDL_AudioDeviceID mUscita = 0;
		FILE* mRegistrazione = nullptr;
#endif
	} gAudio;

	typedef std::lock_guard<std::recursive_mutex> Blocco;

	static void chiudiMusica() {
		Musica& m = gAudio.mMusica;
		if (m.mTipo == MUSICA_MP3) drmp3_uninit(&m.mMp3);
		if (m.mTipo == MUSICA_WAV) drwav_uninit(&m.mWav);
		if (m.mTipo == MUSICA_OGG) stb_vorbis_close(m.mOgg);
		free(m.mFile);
		m.mFile = nullptr;
		if (m.mAperto != NESSUN_FILE) chiudiFileMusica(m.mAperto);
		m.mAperto = NESSUN_FILE;
		m.mOgg = nullptr;
		m.mTipo = NESSUNA;
		m.mQuadriPezzo = 0;
		m.mPosizione = 0;
		m.mQuadriSuonati = 0;
		m.mInPausa = false;
	}

	// Legge altri quadri nel pezzo; restituisce quanti ne ha letti.
	static int leggiMusica(Musica& m) {
		const int massimo = 1152 * 2 / std::max(m.mCanali, 2);
		int16_t grezzo[1152 * 2];
		int letti = 0;
		if (m.mTipo == MUSICA_MP3) letti = int(drmp3_read_pcm_frames_s16(&m.mMp3, massimo, grezzo));
		else if (m.mTipo == MUSICA_WAV) letti = int(drwav_read_pcm_frames_s16(&m.mWav, massimo, grezzo));
		else if (m.mTipo == MUSICA_OGG) letti = stb_vorbis_get_samples_short_interleaved(m.mOgg, m.mCanali, grezzo, massimo * m.mCanali);
		for (int i = 0; i < letti; i++) {
			m.mPezzo[i * 2] = grezzo[i * m.mCanali];
			m.mPezzo[i * 2 + 1] = grezzo[i * m.mCanali + (m.mCanali > 1 ? 1 : 0)];
		}
		return letti;
	}

	static void riavvolgiMusica(Musica& m) {
		if (m.mTipo == MUSICA_MP3) drmp3_seek_to_pcm_frame(&m.mMp3, 0);
		else if (m.mTipo == MUSICA_WAV) drwav_seek_to_pcm_frame(&m.mWav, 0);
		else if (m.mTipo == MUSICA_OGG) stb_vorbis_seek_start(m.mOgg);
		m.mQuadriSuonati = 0;
	}

	// Carica il pezzo successivo, ricominciando da capo se la musica si ripete.
	static bool avanzaPezzo(Musica& m) {
		if (m.mQuadriPezzo > 0) {
			m.mUltimo[0] = m.mPezzo[(m.mQuadriPezzo - 1) * 2];
			m.mUltimo[1] = m.mPezzo[(m.mQuadriPezzo - 1) * 2 + 1];
			m.mPosizione -= m.mQuadriPezzo;
		}
		int letti = leggiMusica(m);
		if (!letti && m.mRipeti) {
			riavvolgiMusica(m);
			letti = leggiMusica(m);
		}
		m.mQuadriPezzo = letti;
		m.mQuadriSuonati += letti;
		return letti > 0;
	}

	static void lati(float tLato, float& oSinistra, float& oDestra) {
		oSinistra = tLato > 0 ? 1 - tLato : 1;
		oDestra = tLato < 0 ? 1 + tLato : 1;
	}

	static void mescolaMusica(float* tUscita, int tQuadri) {
		Musica& m = gAudio.mMusica;
		if (m.mTipo == NESSUNA || m.mInPausa) return;
		float sinistra, destra;
		lati(gAudio.mLatoMusica, sinistra, destra);
		sinistra *= gAudio.mVolumeMusica;
		destra *= gAudio.mVolumeMusica;
		const double passo = double(m.mFrequenza) / FREQUENZA_USCITA;
		for (int i = 0; i < tQuadri; i++) {
			while (m.mPosizione >= m.mQuadriPezzo) {
				if (!avanzaPezzo(m)) { chiudiMusica(); return; }
			}
			const int q = int(m.mPosizione);
			const float t = float(m.mPosizione - q);
			const int16_t* ora = &m.mPezzo[q * 2];
			const int16_t* prima = q ? ora - 2 : m.mUltimo;
			tUscita[i * 2] += (prima[0] + (ora[0] - prima[0]) * t) * sinistra;
			tUscita[i * 2 + 1] += (prima[1] + (ora[1] - prima[1]) * t) * destra;
			m.mPosizione += passo;
		}
	}

	static inline float campione(const Effetto& e, uint32_t tQuadro, int tCanale) {
		const uint32_t i = tQuadro * e.mCanali + (e.mCanali > 1 ? tCanale : 0);
		if (e.mBit == 8) return float((int(e.mDati[i]) - 128) << 8);
		return float(((const int16_t*)e.mDati.data())[i]);
	}

	static void mescolaVoce(Voce& v, float* tUscita, int tQuadri) {
		const Effetto& e = *v.mEffetto;
		float sinistra, destra;
		lati(v.mLato, sinistra, destra);
		sinistra *= v.mVolume;
		destra *= v.mVolume;
		for (int i = 0; i < tQuadri; i++) {
			if (v.mPosizione >= e.mQuadri) {
				if (!v.mRipeti) { v.mEffetto = nullptr; return; }
				v.mPosizione = fmod(v.mPosizione, double(e.mQuadri));
			}
			const uint32_t q = uint32_t(v.mPosizione);
			const uint32_t dopo = q + 1 < e.mQuadri ? q + 1 : (v.mRipeti ? 0 : q);
			const float t = float(v.mPosizione - q);
			const float a = campione(e, q, 0);
			const float s = a + (campione(e, dopo, 0) - a) * t;
			tUscita[i * 2] += s * sinistra;
			if (e.mCanali > 1) {
				const float b = campione(e, q, 1);
				tUscita[i * 2 + 1] += (b + (campione(e, dopo, 1) - b) * t) * destra;
			}
			else tUscita[i * 2 + 1] += s * destra;
			v.mPosizione += v.mPasso;
		}
	}

	static void mescola(int16_t* tUscita, int tQuadri) {
		static float somma[4096 * 2];
		while (tQuadri > 0) {
			const int n = std::min(tQuadri, 4096);
			memset(somma, 0, sizeof(float) * 2 * n);
			{
				Blocco blocco(gAudio.mBlocco);
				mescolaMusica(somma, n);
				for (auto& v : gAudio.mVoci) if (v.mEffetto) mescolaVoce(v, somma, n);
			}
			for (int i = 0; i < n * 2; i++) tUscita[i] = int16_t(std::max(-32768.f, std::min(32767.f, somma[i])));
			tUscita += n * 2;
			tQuadri -= n;
		}
	}

#ifdef VITA
	static const int QUADRI_VITA = 1024;

	// Dati del suono per il diario delle prove (CDZ_STATO).
	static int gPicco = 0, gBlocchiUsciti = 0, gUltimaRisposta = 0;

	static int filoAudio(SceSize, void*) {
		static int16_t blocchi[2][QUADRI_VITA * 2];
		int quale = 0;
		while (gAudio.mAttivo) {
			mescola(blocchi[quale], QUADRI_VITA);
			for (int i = 0; i < QUADRI_VITA * 2; i++) gPicco = std::max(gPicco, abs(int(blocchi[quale][i])));
			gUltimaRisposta = sceAudioOutOutput(gAudio.mPorta, blocchi[quale]);	// aspetta che il blocco precedente sia finito
			gBlocchiUsciti++;
			quale ^= 1;
		}
		return 0;
	}

	static void apriUscita() {
		gAudio.mPorta = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, QUADRI_VITA, FREQUENZA_USCITA, SCE_AUDIO_OUT_MODE_STEREO);
		if (gAudio.mPorta < 0) { logErrorFormat("Porta audio non aperta: %X", gAudio.mPorta); return; }
		if (getenv("CDZ_MUTO")) { // prove mute: l'audio lavora come sempre ma non si sente
			int muto[2] = { 0, 0 };
			sceAudioOutSetVolume(gAudio.mPorta, SceAudioOutChannelFlag(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), muto);
		}
		gAudio.mAttivo = true;
		const int PRIMA_DEL_GIOCO = 96;	// la console accetta da 64 (il primo) a 191; fuori da qui il filo non nasce e il gioco e' muto
		gAudio.mFilo = sceKernelCreateThread("audio", filoAudio, PRIMA_DEL_GIOCO, 0x20000, 0, 0, NULL);
		const int partito = gAudio.mFilo < 0 ? gAudio.mFilo : sceKernelStartThread(gAudio.mFilo, 0, NULL);
		if (partito < 0) {
			logErrorFormat("Filo audio non partito: %X", partito);
			if (gAudio.mFilo >= 0) sceKernelDeleteThread(gAudio.mFilo);
			sceAudioOutReleasePort(gAudio.mPorta);
			gAudio.mAttivo = false;
		}
	}

	void scriviStatoAudio(FILE* f) {
		int volume = -1;
		const int esito = sceAVConfigGetSystemVol(&volume);
		fprintf(f, "audio porta %X padrona %X risposta %X blocchi %d picco %d musica %d volume_musica %.2f volume_effetti %.2f volume_console %d (%X)\n",
			gAudio.mPorta, sceAudioOutGetAdopt(SCE_AUDIO_OUT_PORT_TYPE_BGM), gUltimaRisposta, gBlocchiUsciti, gPicco, int(gAudio.mMusica.mTipo),
			gAudio.mVolumeMusica, gAudio.mVolumeEffetti, volume, esito);
		gPicco = 0;
	}

	static void chiudiUscita() {
		if (!gAudio.mAttivo) return;
		gAudio.mAttivo = false;
		sceKernelWaitThreadEnd(gAudio.mFilo, NULL, NULL);
		sceKernelDeleteThread(gAudio.mFilo);
		sceAudioOutReleasePort(gAudio.mPorta);
	}
#else
	static void riempiSDL(void*, Uint8* tDati, int tLunghezza) {
		mescola((int16_t*)tDati, tLunghezza / 4);
		if (gAudio.mRegistrazione) fwrite(tDati, 1, tLunghezza, gAudio.mRegistrazione);
	}

	static void apriUscita() {
		// CDZ_REGISTRA=file salva quello che si sentirebbe (16 bit stereo a 48000): serve per le prove mute
		if (const char* file = getenv("CDZ_REGISTRA")) gAudio.mRegistrazione = fopen(file, "wb");
		if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { logErrorFormat("Audio non disponibile: %s", SDL_GetError()); return; }
		SDL_AudioSpec richiesta, avuta;
		SDL_zero(richiesta);
		richiesta.freq = FREQUENZA_USCITA;
		richiesta.format = AUDIO_S16SYS;
		richiesta.channels = 2;
		richiesta.samples = 512;
		richiesta.callback = riempiSDL;
		gAudio.mUscita = SDL_OpenAudioDevice(NULL, 0, &richiesta, &avuta, 0);
		if (!gAudio.mUscita) { logErrorFormat("Audio non aperto: %s", SDL_GetError()); return; }
		gAudio.mAttivo = true;
		SDL_PauseAudioDevice(gAudio.mUscita, 0);
	}

	static void chiudiUscita() {
		if (gAudio.mAttivo) SDL_CloseAudioDevice(gAudio.mUscita);
		gAudio.mAttivo = false;
		if (gAudio.mRegistrazione) fclose(gAudio.mRegistrazione);
		gAudio.mRegistrazione = nullptr;
	}
#endif

	void initSound() { apriUscita(); }

	void shutdownSound() {
		chiudiUscita();
		Blocco blocco(gAudio.mBlocco);
		chiudiMusica();
	}

	void updateSound() {}

	float getVolume() { return gAudio.mVolumeMusica; }
	void setVolume(float tVolume) { gAudio.mVolumeMusica = tVolume; }
	float getPanningValue() { return gAudio.mLatoMusica; }
	void setPanningValue(float tPanning) { gAudio.mLatoMusica = tPanning; }

	static size_t leggiFile(void*, void* tDove, size_t tQuanti) { return leggiDa(gAudio.mMusica.mAperto, tDove, tQuanti); }
	static drmp3_bool32 spostaFile(void*, int tScarto, drmp3_seek_origin tDa) {
		const int da = tDa == DRMP3_SEEK_SET ? SEEK_SET : tDa == DRMP3_SEEK_CUR ? SEEK_CUR : SEEK_END;
		spostaIn(gAudio.mMusica.mAperto, tScarto, da);
		return DRMP3_TRUE;
	}
	static drmp3_bool32 puntoFile(void*, drmp3_int64* oPunto) { *oPunto = puntoIn(gAudio.mMusica.mAperto); return DRMP3_TRUE; }

	static void suonaMusica(const char* tPath, bool tRipeti) {
		{
			Blocco blocco(gAudio.mBlocco);
			chiudiMusica();
		}
		const FileMusica file = apriMusica(tPath);
		if (file == NESSUN_FILE) { logErrorFormat("Musica non trovata: %s", tPath); return; }
		spostaIn(file, 0, SEEK_END);
		const size_t lunghezza = size_t(puntoIn(file));
		spostaIn(file, 0, SEEK_SET);
		char firma[4] = {};
		leggiDa(file, firma, 4);
		spostaIn(file, 0, SEEK_SET);
		if (memcmp(firma, "OggS", 4) && memcmp(firma, "RIFF", 4)) {
			Blocco blocco(gAudio.mBlocco);
			Musica& m = gAudio.mMusica;
			m.mAperto = file;
			if (drmp3_init(&m.mMp3, leggiFile, spostaFile, puntoFile, NULL, NULL, NULL)) {
				m.mTipo = MUSICA_MP3; m.mCanali = m.mMp3.channels; m.mFrequenza = m.mMp3.sampleRate; m.mRipeti = tRipeti;
			}
			else {
				logErrorFormat("Formato musicale non riconosciuto: %s", tPath);
				chiudiMusica();
			}
			return;
		}
		uint8_t* dati = (uint8_t*)malloc(lunghezza + 1);
		if (dati) leggiDa(file, dati, lunghezza);
		chiudiFileMusica(file);
		if (!dati || lunghezza < 16) { free(dati); return; }

		Blocco blocco(gAudio.mBlocco);
		Musica& m = gAudio.mMusica;
		// il formato si riconosce dal contenuto: l'estensione a volte mente
		if (!memcmp(dati, "OggS", 4)) {
			int errore = 0;
			m.mOgg = stb_vorbis_open_memory(dati, int(lunghezza), &errore, NULL);
			if (m.mOgg) {
				const stb_vorbis_info info = stb_vorbis_get_info(m.mOgg);
				m.mTipo = MUSICA_OGG; m.mCanali = info.channels; m.mFrequenza = info.sample_rate;
			}
		}
		else if (!memcmp(dati, "RIFF", 4) && drwav_init_memory(&m.mWav, dati, lunghezza, NULL)) {
			m.mTipo = MUSICA_WAV; m.mCanali = m.mWav.channels; m.mFrequenza = m.mWav.sampleRate;
		}
		if (m.mTipo == NESSUNA && drmp3_init_memory(&m.mMp3, dati, lunghezza, NULL)) {
			m.mTipo = MUSICA_MP3; m.mCanali = m.mMp3.channels; m.mFrequenza = m.mMp3.sampleRate;
		}
		if (m.mTipo == NESSUNA) { logErrorFormat("Formato musicale non riconosciuto: %s", tPath); free(dati); return; }
		m.mFile = dati;
		m.mRipeti = tRipeti;
	}

	void streamMusicFile(const char* tPath) { suonaMusica(tPath, true); }
	void streamMusicFileOnce(const char* tPath) { suonaMusica(tPath, false); }

	void stopStreamingMusicFile() {
		Blocco blocco(gAudio.mBlocco);
		chiudiMusica();
	}

	uint64_t getStreamingSoundTimeElapsedInMilliseconds() {
		Blocco blocco(gAudio.mBlocco);
		const Musica& m = gAudio.mMusica;
		if (m.mTipo == NESSUNA) return 0;
		return uint64_t((m.mQuadriSuonati - m.mQuadriPezzo + m.mPosizione) * 1000.0 / m.mFrequenza);
	}

	int isPlayingStreamingMusic() { return gAudio.mMusica.mTipo != NESSUNA; }
	void stopMusic() { stopStreamingMusicFile(); }
	void pauseMusic() { gAudio.mMusica.mInPausa = true; }
	void resumeMusic() { gAudio.mMusica.mInPausa = false; }

	void crossFadeMusicLayer(const char* tNewPath, bool tIsLooping) {
		if (isPlayingStreamingMusic()) suonaMusica(tNewPath, tIsLooping);
	}

	static void suonaTraccia(int tTraccia, bool tRipeti) {
		char percorso[64];
		snprintf(percorso, sizeof percorso, "tracks/%d.wav", tTraccia);
		suonaMusica(percorso, tRipeti);
	}

	void playTrack(int tTrack) { suonaTraccia(tTrack, true); }
	void playTrackOnce(int tTrack) { suonaTraccia(tTrack, false); }
	void stopTrack() { stopMusic(); }
	void pauseTrack() { pauseMusic(); }
	void resumeTrack() { resumeMusic(); }

	// Il gioco non usa il microfono.
	static void niente(void*) {}
	ActorBlueprint getMicrophoneHandlerActorBlueprint() { return makeActorBlueprint(niente, niente, niente); }
	float getMicrophoneVolume() { return 0; }

	void initSoundEffects() {}
	void setupSoundEffectHandler() {}

	void shutdownSoundEffectHandler() {
		Blocco blocco(gAudio.mBlocco);
		stopAllSoundEffects();
		gAudio.mEffetti.clear();
	}

	void setSoundEffectCompression(int /*tIsEnabled*/) {}

	static uint32_t numero32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
	static uint32_t numero16(const uint8_t* p) { return p[0] | (p[1] << 8); }

	// Legge un WAV non compresso saltando i blocchi che non servono.
	static bool leggiWavSemplice(const uint8_t* p, size_t n, Effetto& e) {
		if (n < 12 || memcmp(p, "RIFF", 4) || memcmp(p + 8, "WAVE", 4)) return false;
		int formato = 0;
		for (size_t i = 12; i + 8 <= n;) {
			const size_t lungo = std::min(size_t(numero32(p + i + 4)), n - i - 8);
			const uint8_t* dentro = p + i + 8;
			if (!memcmp(p + i, "fmt ", 4) && lungo >= 16) {
				formato = numero16(dentro);
				e.mCanali = numero16(dentro + 2);
				e.mFrequenza = numero32(dentro + 4);
				e.mBit = numero16(dentro + 14);
			}
			else if (!memcmp(p + i, "data", 4)) {
				if (formato != 1 || (e.mBit != 8 && e.mBit != 16) || e.mCanali < 1 || e.mCanali > 2) return false;
				e.mQuadri = uint32_t(lungo / (e.mCanali * e.mBit / 8));
				e.mDati.assign(dentro, dentro + size_t(e.mQuadri) * e.mCanali * e.mBit / 8);
				return true;
			}
			i += 8 + lungo + (lungo & 1);
		}
		return false;
	}

	// Un suono guasto resta muto, ma non deve impedire di caricare gli altri.
	static int aggiungiEffetto(const uint8_t* tDati, size_t tLunghezza) {
		Effetto e;
		if (!leggiWavSemplice(tDati, tLunghezza, e)) {
			e = Effetto();
			unsigned int canali = 0, frequenza = 0;
			drwav_uint64 quadri = 0;
			drwav_int16* pcm = tLunghezza ? drwav_open_memory_and_read_pcm_frames_s16(tDati, tLunghezza, &canali, &frequenza, &quadri, NULL) : NULL;
			if (pcm && canali >= 1 && canali <= 2) {
				e.mCanali = canali; e.mFrequenza = frequenza; e.mQuadri = uint32_t(quadri);
				e.mDati.assign((uint8_t*)pcm, (uint8_t*)pcm + size_t(quadri) * canali * 2);
			}
			else logWarning("Effetto sonoro non leggibile: restera' muto");
			if (pcm) drwav_free(pcm, NULL);
		}
		Blocco blocco(gAudio.mBlocco);
		const int id = gAudio.mProssimoID++;
		gAudio.mEffetti[id] = std::move(e);
		return id;
	}

	int loadSoundEffect(const char* tPath) {
		Buffer b = fileToBuffer(tPath);
		const int id = aggiungiEffetto((const uint8_t*)b.mData, b.mLength);
		freeBuffer(b);
		return id;
	}

	int loadSoundEffectFromBuffer(const Buffer& tBuffer) { return aggiungiEffetto((const uint8_t*)tBuffer.mData, tBuffer.mLength); }

	void unloadSoundEffect(int tID) {
		Blocco blocco(gAudio.mBlocco);
		for (auto& v : gAudio.mVoci) if (v.mEffetto && v.mID == tID) v.mEffetto = nullptr;
		gAudio.mEffetti.erase(tID);
	}

	int playSoundEffect(int tID) { return playSoundEffectChannel(tID, -1, gAudio.mVolumeEffetti); }

	int playSoundEffectChannel(int tID, int tChannel, float tVolume, float tFreqMul, int tIsLooping) {
		Blocco blocco(gAudio.mBlocco);
		const auto it = gAudio.mEffetti.find(tID);
		if (it == gAudio.mEffetti.end()) return -1;
		int canale = -1;
		if (tChannel >= 0) canale = tChannel % CANALI_FISSI;
		else {
			for (int i = CANALI_FISSI; i < CANALI_TOTALI && canale < 0; i++) if (!gAudio.mVoci[i].mEffetto) canale = i;
			if (canale < 0) return -1;
		}
		Voce& v = gAudio.mVoci[canale];
		v = Voce();
		if (!it->second.mQuadri) return canale;
		v.mID = tID;
		v.mVolume = std::max(tVolume, 0.f);
		v.mPasso = double(it->second.mFrequenza) / FREQUENZA_USCITA * (tFreqMul > 0 ? tFreqMul : 1);
		v.mRipeti = tIsLooping != 0;
		v.mEffetto = &it->second;
		return canale;
	}

	int playSoundEffectFile(const std::string& tPath) { return playSoundEffect(loadSoundEffect(tPath.c_str())); }

	static bool canaleValido(int tChannel) { return tChannel >= 0 && tChannel < CANALI_TOTALI; }

	void stopSoundEffect(int tChannel) {
		Blocco blocco(gAudio.mBlocco);
		if (canaleValido(tChannel)) gAudio.mVoci[tChannel].mEffetto = nullptr;
	}

	void stopAllSoundEffects() {
		Blocco blocco(gAudio.mBlocco);
		for (auto& v : gAudio.mVoci) v.mEffetto = nullptr;
	}

	void panSoundEffect(int tChannel, float tPanning) {
		Blocco blocco(gAudio.mBlocco);
		if (canaleValido(tChannel)) gAudio.mVoci[tChannel].mLato = std::max(-1.f, std::min(1.f, tPanning));
	}

	int isSoundEffectPlayingOnChannel(int tChannel) { return canaleValido(tChannel) && gAudio.mVoci[tChannel].mEffetto != nullptr; }

	float getSoundEffectVolume() { return gAudio.mVolumeEffetti; }
	void setSoundEffectVolume(float tVolume) { gAudio.mVolumeEffetti = tVolume; }

}
