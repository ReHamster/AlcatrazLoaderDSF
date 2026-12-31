#pragma once

#include <detours.h>

// Voice chat of the game. It sent only loud speech with the lowest quality and played it 4 times louder than recorded.
// The game has everything to clean up the recorded voice, but never calls it.
namespace VoiceChat
{
	// The voice is 8 kHz mono, 20 ms in a frame
	static constexpr int kFrameSize = 160;
	static constexpr DWORD kRecordPeriod = 100;		// ms, instead of 500
	static constexpr int kSilentPeriodsToStop = 5;
	static constexpr unsigned int kPlaybackReserve = 1600;		// samples, the sound engine takes up to 1024 at once

	struct VoiceRecorder
	{
		char _unknown[0x6C];
		void* m_encoder;
		int m_frameSize;
		int m_sampleRate;
		void* m_preprocessor;
		void* m_resampler;
		void* m_microphone;
	};
	static_assert(offsetof(VoiceRecorder, m_microphone) == 0x80, "VoiceRecorder layout");

	// Gives the voices of all players to the sound engine, which reads them in its own thread
	struct CVOIPManager
	{
		static constexpr unsigned int kSize = 0x6000;

		bool m_isInitialised;
		int m_gameObject;
		int m_playingId;
		float m_samples[kSize];
		volatile unsigned int m_writePos;
		volatile unsigned int m_readPos;
		volatile unsigned int m_numFree;

		unsigned int NumSamples() const { return (m_writePos - m_readPos + kSize) % kSize; }

		void Add(float sample)
		{
			m_samples[m_writePos] = sample;
			m_writePos = (m_writePos + 1) % kSize;
		}
	};
	static_assert(offsetof(CVOIPManager, m_numFree) == 0x18014, "CVOIPManager layout");

	using StartVoiceChat_t = bool(__fastcall*)(void*, void*, int);
	using InitRecorder_t = bool(__fastcall*)(VoiceRecorder*);
	using CopyRecordedVoice_t = unsigned int(__fastcall*)(VoiceRecorder*, void*, const short*, int, short*, int*);
	using IsSpeech_t = bool(__fastcall*)(VoiceRecorder*, void*, const short*, unsigned int);
	using DecodeVoice_t = void(__fastcall*)(void*);
	using PlayVoice_t = void(__fastcall*)(CVOIPManager*, void*, const short*, unsigned int);
	using SpeexCtl_t = int(__cdecl*)(void*, int, void*);
	using SpeexPreprocess_t = int(__cdecl*)(void*, short*);

	static StartVoiceChat_t origStartVoiceChat = (StartVoiceChat_t)0x004F7320;
	static InitRecorder_t origInitRecorder = (InitRecorder_t)0x004F5BF0;
	static CopyRecordedVoice_t origCopyRecordedVoice = (CopyRecordedVoice_t)0x004F5910;
	static IsSpeech_t origIsSpeech = (IsSpeech_t)0x004F5DD0;
	static DecodeVoice_t origDecodeVoice = (DecodeVoice_t)0x004F5400;
	static PlayVoice_t origPlayVoice = (PlayVoice_t)0x004F4F90;
	static const SpeexCtl_t speexEncoderCtl = (SpeexCtl_t)0x00B56DC0;
	static const SpeexCtl_t speexPreprocessCtl = (SpeexCtl_t)0x00B5A3C0;
	static const SpeexPreprocess_t speexPreprocess = (SpeexPreprocess_t)0x00B5A910;

	static CVOIPManager** const s_voipManager = (CVOIPManager**)0x0124A7DC;
	static DWORD* const s_recordPeriod = (DWORD*)0x004F61D9;

	static short s_frame[kFrameSize];
	static int s_frameFilled = 0;
	static int s_silentPeriods = kSilentPeriodsToStop;

	// Without it the microphone is not opened, nothing is sent and heard
	inline bool __fastcall StartVoiceChat_Disabled(void*, void*, int)
	{
		return false;
	}

	inline bool __fastcall InitRecorder_Hooked(VoiceRecorder* self)
	{
		if (!origInitRecorder(self) || self->m_frameSize != kFrameSize)
			return false;

		s_frameFilled = 0;
		s_silentPeriods = kSilentPeriodsToStop;

		float quality = 8.0f;		// of 10, was 1
		float volume = 8000.0f;		// the game gives an integer here by mistake
		int speechStart = 80;		// %, noise gives up to 50, was 38
		int speechContinue = 60;	// was 19
		speexEncoderCtl(self->m_encoder, 14 /* SPEEX_SET_VBR_QUALITY */, &quality);
		speexPreprocessCtl(self->m_preprocessor, 6 /* SPEEX_PREPROCESS_SET_AGC_LEVEL */, &volume);
		speexPreprocessCtl(self->m_preprocessor, 14 /* SPEEX_PREPROCESS_SET_PROB_START */, &speechStart);
		speexPreprocessCtl(self->m_preprocessor, 16 /* SPEEX_PREPROCESS_SET_PROB_CONTINUE */, &speechContinue);
		return true;
	}

	// Removes noise, evens the volume and looks for speech. Gives only whole frames, the rest waits for the next period
	inline unsigned int __fastcall CopyRecordedVoice_Hooked(VoiceRecorder* self, void*, const short* recorded, int size, short* voice, int* voiceSize)
	{
		unsigned int numSamples = 0;
		bool isSpeech = false;

		for (int i = 0; i < size / 2; ++i)
		{
			s_frame[s_frameFilled++] = recorded[i];
			if (s_frameFilled < kFrameSize)
				continue;

			s_frameFilled = 0;
			if (speexPreprocess(self->m_preprocessor, s_frame))
				isSpeech = true;

			memcpy(voice + numSamples, s_frame, sizeof(s_frame));
			numSamples += kFrameSize;
		}

		s_silentPeriods = isSpeech ? 0 : s_silentPeriods + 1;
		*voiceSize = numSamples * 2;
		return numSamples;
	}

	inline bool __fastcall IsSpeech_Hooked(VoiceRecorder*, void*, const short*, unsigned int)
	{
		return s_silentPeriods < kSilentPeriodsToStop;
	}

	// Voices of players wait in their own buffers until it is time to mix them, otherwise they were played one after another
	inline void __fastcall DecodeVoice_Hooked(void* self)
	{
		const CVOIPManager* manager = *s_voipManager;
		if (!manager || manager->NumSamples() < kPlaybackReserve)
			origDecodeVoice(self);
	}

	inline void __fastcall PlayVoice_Hooked(CVOIPManager* self, void*, const short* samples, unsigned int count)
	{
		// the sound engine makes it 4 times quieter
		constexpr float volume = 4.0f / 32768.0f;

		if (!self->m_playingId)
			return;

		// a phrase starts, keep a reserve for late packets
		if (!self->NumSamples())
		{
			for (unsigned int i = 0; i < kPlaybackReserve; ++i)
				self->Add(0.0f);
		}

		for (unsigned int i = 0; i < count; ++i)
			self->Add(samples[i] * volume);

		// two threads change this counter without a lock, the errors added up
		self->m_numFree = CVOIPManager::kSize - 1 - self->NumSamples();
	}

	// Call inside a Detours transaction
	inline void AttachHooks(bool isEnabled)
	{
		if (!isEnabled)
		{
			DetourAttach((void**)&origStartVoiceChat, StartVoiceChat_Disabled);
			return;
		}

		DetourAttach((void**)&origInitRecorder, InitRecorder_Hooked);
		DetourAttach((void**)&origCopyRecordedVoice, CopyRecordedVoice_Hooked);
		DetourAttach((void**)&origIsSpeech, IsSpeech_Hooked);
		DetourAttach((void**)&origDecodeVoice, DecodeVoice_Hooked);
		DetourAttach((void**)&origPlayVoice, PlayVoice_Hooked);

		DWORD protection;
		if (VirtualProtect(s_recordPeriod, sizeof(DWORD), PAGE_EXECUTE_READWRITE, &protection))
		{
			*s_recordPeriod = kRecordPeriod;
			VirtualProtect(s_recordPeriod, sizeof(DWORD), protection, &protection);
		}
	}
}
