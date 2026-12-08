#pragma once
#include <string>
#include <unordered_map>
#include <chrono>
#include <cstdint>
#include "ivoicecodec.h"
#include "voicefx_dsp.h"

struct PlayerFx {
	IVoiceCodec* codec = nullptr;
	int effect = 0;
	VoiceFxState dsp;
	bool active = false;
	std::chrono::steady_clock::time_point lastPacket;
	void* cl = nullptr;
	int64_t xuid = 0;
	uint64_t steamid = 0;
};

struct EightbitState {
	int crushFactor = 350;
	float gainFactor = 1.2;
	bool broadcastPackets = false;
	bool clicksEnabled = true;
	int desampleRate = 2;
	uint16_t port = 4000;
	std::string ip = "127.0.0.1";
	std::unordered_map<int, PlayerFx> afflictedPlayers;
};