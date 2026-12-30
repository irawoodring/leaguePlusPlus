// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/audio.cc
//
// Loads .wav files, and mixes several sounds together.

// Our own header first. See log.cc for the reason.
#include "engine/services/audio.h"

// The SDL library, which finds the loudspeaker on every kind of computer.
#include <SDL3/SDL.h>

#include <memory>
#include <string>

// For LogError(), which tells the programmer about problems.
#include "engine/platform/log.h"

namespace league {

// A subsystem is one part of SDL. Window started the video part.
Audio::Audio() {
  // "Default playback" is whichever loudspeaker or headphones the player has
  // chosen in their system settings.
  if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
  }

  // Many computers have no loudspeaker, such as the servers that run tests. A
  // silent game is much better than one that will not start, so we carry on.
  if (!device_) {
    LogError(std::string("Playing without sound: ") + SDL_GetError());
    return;
  }

  // A VOICE can play one sound at a time, like a singer. With 16 of them, a
  // coin can still ring while the player jumps.
  constexpr int kVoiceCount = 16;

  // 16-bit numbers, one channel, 44,100 per second: the format our sample
  // sounds use. Play() changes it if a sound is different.
  const SDL_AudioSpec format{SDL_AUDIO_S16, 1, 44100};

  // Connect ("bind") each voice to the loudspeaker. SDL then mixes them
  // together for us.
  for (int i = 0; i < kVoiceCount; ++i) {
    // Creating a voice could fail. Keep it only if both steps worked, and
    // otherwise throw it away.
    SDL_AudioStream* voice = SDL_CreateAudioStream(&format, nullptr);
    if (voice && SDL_BindAudioStream(device_, voice)) {
      voices_.push_back(voice);
    } else {
      SDL_DestroyAudioStream(voice);
    }
  }

  // One more, only for the music. If this fails, there is simply no music.
  music_voice_ = SDL_CreateAudioStream(&format, nullptr);
  if (music_voice_ && !SDL_BindAudioStream(device_, music_voice_)) {
    SDL_DestroyAudioStream(music_voice_);
    music_voice_ = nullptr;
  }
}

// Give everything back: first the voices, and then the loudspeaker.
Audio::~Audio() {
  for (SDL_AudioStream* voice : voices_) {
    SDL_DestroyAudioStream(voice);
  }
  SDL_DestroyAudioStream(music_voice_);  // Null is fine. SDL checks for us.
  if (device_) {
    SDL_CloseAudioDevice(device_);
  }
}

// make_shared makes a Sound, and a shared_ptr that owns it.
std::shared_ptr<const Sound> Audio::Load(const std::string& path) {
  auto sound = std::make_shared<Sound>();

  // SDL gives back two answers, but a C function can only return one value.
  // So we pass the ADDRESS (&) of our own variables, and SDL fills them in.
  Uint8* data = nullptr;

  // The length of the sound, in bytes.
  Uint32 bytes = 0;

  // "->" reaches a member through a pointer. sound->format means the same as
  // (*sound).format.
  if (!SDL_LoadWAV(path.c_str(), &sound->format, &data, &bytes)) {
    // Say which file it was, and what SDL thinks went wrong.
    LogError("Could not load sound " + path + ": " + SDL_GetError());

    // No sound. The caller has to check for this.
    return nullptr;
  }

  // Copy the bytes into our vector, and then free SDL's copy. "data + bytes"
  // is the address just past the end of the list.
  sound->samples.assign(data, data + bytes);
  SDL_free(data);
  return sound;
}

// Look for a voice that has finished its last sound.
void Audio::Play(const Sound& sound, float volume) {
  for (SDL_AudioStream* voice : voices_) {
    // "continue" skips to the next turn of the loop.
    if (SDL_GetAudioStreamQueued(voice) > 0) {
      continue;  // busy
    }

    // Prepare the voice, and then hand it the whole sound at once. SDL
    // plays it in the background, while the game carries on.
    SDL_SetAudioStreamFormat(voice, &sound.format, nullptr);

    // "Gain" is the technical word for volume.
    SDL_SetAudioStreamGain(voice, volume);
    SDL_PutAudioStreamData(voice, sound.samples.data(),
                           static_cast<int>(sound.samples.size()));

    // "There is no more to come", so SDL plays right to the end of the
    // sound.
    SDL_FlushAudioStream(voice);

    // We have found a voice and used it, so the work is done.
    return;
  }
  // Every voice is busy. Dropping one more sound is rarely noticed.
}

void Audio::PlayMusic(const Sound& new_music, float volume) {
  // We compare two ADDRESSES here: is it the very same Sound? If not, throw
  // away what is left of the old piece.
  if (music_ != &new_music) {
    StopMusic();
    music_ = &new_music;
    if (music_voice_) {
      SDL_SetAudioStreamFormat(music_voice_, &music_->format, nullptr);
    }
  }
  if (music_voice_) {
    SDL_SetAudioStreamGain(music_voice_, volume);
  }

  // Hand over the beginning now, and do not wait for the next picture.
  Update();
}

void Audio::StopMusic() {
  music_ = nullptr;

  // Forget everything that is still waiting to be played.
  if (music_voice_) {
    SDL_ClearAudioStream(music_voice_);
  }
}

// The loudspeaker has a volume of its own, on top of the volume of each voice.
// So one line is enough to silence them all.
void Audio::set_muted(bool mute) {
  muted_ = mute;
  if (device_) {
    SDL_SetAudioDeviceGain(device_, muted_ ? 0.0f : 1.0f);
  }
}

// HOW MUSIC REPEATS
// A voice is like a pipe. We pour sound in at one end, and the loudspeaker
// takes it out at the other. If the pipe ever runs dry, there is silence. So we
// look at it often, and when it gets low, we pour in the whole piece once more.
// The next copy follows directly after the last one, and nobody hears a gap.
//
// Video players work in the same way, and call it BUFFERING.
void Audio::Update() {
  // An empty piece would never fill the pipe, and the loop below would run
  // for ever.
  if (!music_voice_ || !music_ || music_->samples.empty()) {
    return;
  }

  // How many bytes there are in one second of this music: numbers per second,
  // times channels, times the size of a number.
  const SDL_AudioSpec& format = music_->format;
  const int second = format.freq * format.channels *
                     static_cast<int>(SDL_AUDIO_BYTESIZE(format.format));

  // Keep at least two seconds in the pipe. Then the music survives a short
  // hiccup, such as loading a level.
  const int size = static_cast<int>(music_->samples.size());
  while (SDL_GetAudioStreamQueued(music_voice_) < 2 * second) {
    // If SDL refuses, for example because there is no memory left, trying
    // again at once would not help.
    if (!SDL_PutAudioStreamData(music_voice_, music_->samples.data(), size)) {
      return;
    }
  }
}

}  // namespace league
