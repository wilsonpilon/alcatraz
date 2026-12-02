#pragma once

#include "game_model.h"
#include "audio.h"

void GameUI_Init(const GameState* state, Language language);
void GameUI_Inventory(const GameState* state, Language language);
void GameUI_Scene(const GameState* state, Language language);
void GameUI_RoomTitle(const GameState* state, Language language);
void GameUI_Result(const GameState* state, Language language, GameResult result);
void GameUI_Input(const c8* input);
void GameUI_Map(const GameState* state, Language language, bool show_objects);
void GameUI_MapLegend(Language language);
void GameUI_DebugPrompt(Language language);
void GameUI_DebugFailure(Language language);
void GameUI_DebugObjectsUnavailable(Language language);
void GameUI_AudioStatus(Language language, AudioError error, u8 mode);
