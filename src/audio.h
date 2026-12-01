#pragma once

#include "msxgl.h"

typedef enum
{
	AUDIO_ERROR_NONE,
	AUDIO_ERROR_OPEN,
	AUDIO_ERROR_IO,
	AUDIO_ERROR_FORMAT,
	AUDIO_ERROR_CAPACITY
} AudioError;

typedef enum
{
	AUDIO_EFFECT_STEP,
	AUDIO_EFFECT_DEATH,
	AUDIO_EFFECT_ESCAPE,
	AUDIO_EFFECT_TAKE,
	AUDIO_EFFECT_DROP,
	AUDIO_EFFECT_CONNECT,
	AUDIO_EFFECT_CUT,
	AUDIO_EFFECT_GATE,
	AUDIO_EFFECT_THROW,
	AUDIO_EFFECT_TEAR,
	AUDIO_EFFECT_TIE,
	AUDIO_EFFECT_TALK
} AudioEffect;

void Audio_Initialize(void);
bool Audio_PlayMusic(const c8* path, bool loop);
bool Audio_CacheMusic(u8* buffer, u16 size);
void Audio_StopMusic(void);
void Audio_Shutdown(void);
void Audio_PlayEffect(AudioEffect effect);
void Audio_SetSawMotor(bool enabled);
void Audio_Update(void);
AudioError Audio_GetError(void);
