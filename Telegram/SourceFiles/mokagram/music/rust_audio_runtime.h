// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstdint>

namespace Mokagram::Music::RustAudio {

enum class DecodeStatus : std::uint8_t { Frame, Again, End, Failed };

struct Decoded {
	std::int64_t position;
	DecodeStatus status;
};

// Synchronous operations on FFmpeg objects owned by AudioTrack.
struct Decoder {
	void *context;
	Decoded (*read)(void *);
	void (*saveSkipped)(void *);
	bool (*activate)(void *, bool lastSkipped);
};

enum class PauseAction : std::uint8_t { None, Store, Start, Apply };
struct PauseTransition {
	PauseAction action;
	bool paused;
};

struct SeekStart {
	std::int64_t position;
	std::int64_t previousReceived;
};

// Values agree with Media::Player::State, checked in media_audio.cpp.
enum class MixerState : std::uint8_t {
	Stopped = 0x01,
	StoppedAtEnd = 0x02,
	StoppedAtError = 0x03,
	StoppedAtStart = 0x04,
	Starting = 0x08,
	Playing = 0x10,
	Stopping = 0x18,
	Pausing = 0x20,
	Paused = 0x28,
	PausedAtEnd = 0x30,
	Resuming = 0x38,
};

enum class MixerUpdateAction : std::uint8_t { Ignore, End, Error, Position };
struct MixerUpdate {
	std::int64_t position;
	MixerUpdateAction action;
	bool waiting;
};

enum class MixerSetup : std::uint8_t { Keep, ResetFade, Attach };
struct MixerTransport {
	MixerState state;
	MixerSetup setup;
};

enum class MixerStop : std::uint8_t { Keep, Fade, ResetFade, StopNow };

enum class OutputStep : std::uint8_t { CheckDevice, SetGain, SetOffset, Play };
using ApplyOutputStep = bool (*)(const void *, OutputStep);

extern "C" {

bool mokagram_music_decode_first(Decoder decoder, std::int64_t position, bool eof);
PauseTransition mokagram_music_pause_transition(
	bool paused,
	bool byUser,
	bool buffering,
	bool ready,
	bool started);
SeekStart mokagram_music_seek_start(
	std::int64_t requested,
	std::int64_t previousStart,
	std::int64_t received,
	bool sameMode,
	bool seekable);
MixerUpdate mokagram_music_mixer_update(
	MixerState state,
	bool waiting,
	std::int64_t samples,
	std::int32_t frequency,
	std::int64_t duration);
MixerTransport mokagram_music_mixer_pause(MixerState state, bool fast);
MixerTransport mokagram_music_mixer_resume(MixerState state, bool fast);
MixerStop mokagram_music_mixer_stop(MixerState state);
bool mokagram_music_resume_output(
	bool stopped,
	const void *context,
	ApplyOutputStep apply);

} // extern "C"
} // namespace Mokagram::Music::RustAudio
