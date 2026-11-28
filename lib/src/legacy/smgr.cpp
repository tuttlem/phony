
#include <phony/stdinc.hpp>
#include <phony/fwk/psnd.hpp>

namespace phony {

sound_effect::~sound_effect(void) {
   if (_chunk != nullptr) {
      Mix_FreeChunk(_chunk);
      _chunk = nullptr;
   }
}

music_piece::~music_piece(void) {
   if (_music != nullptr) {
      Mix_FreeMusic(_music);
      _music = nullptr;
   }
}

bool sound_manager::load_sound_from_psnd(const std::string& key, const std::string& filename) {
   if (_sounds.find(key) != _sounds.end()) {
      return false;
   }

   const auto cooked = psnd::load(filename);
   auto* stream = SDL_RWFromConstMem(cooked.wav.data(), static_cast<int>(cooked.wav.size()));
   Mix_Chunk* chunk = stream == nullptr ? nullptr : Mix_LoadWAV_RW(stream, 1);

   if (chunk == nullptr) {
      return false;
   }

   _sounds.emplace(key, std::make_unique<sound_effect>(chunk));
   return true;
}

bool sound_manager::load_music_from_psnd(const std::string& key, const std::string& filename) {
   if (_musics.find(key) != _musics.end()) {
      return false;
   }

   const auto cooked = psnd::load(filename);
   auto* stream = SDL_RWFromConstMem(cooked.wav.data(), static_cast<int>(cooked.wav.size()));
   Mix_Music* music = stream == nullptr ? nullptr : Mix_LoadMUS_RW(stream, 1);

   if (music == nullptr) {
      return false;
   }

   _musics.emplace(key, std::make_unique<music_piece>(music));
   return true;
}

void sound_manager::toggle_music(void) {
   if (music_playing()) {
      Mix_PauseMusic();
   } else {
      Mix_ResumeMusic();
   }
}

void sound_manager::stop_music(void) {
   Mix_HaltMusic();
}

bool sound_manager::music_playing(void) const {
   return Mix_PlayingMusic() != 0 && Mix_PausedMusic() == 0;
}

void sound_manager::play_sound(const std::string& key) {
   const auto sound = _sounds.find(key);
   if (sound == _sounds.end()) {
      throw std::out_of_range("Unknown sound: " + key);
   }
   Mix_PlayChannel(-1, sound->second->chunk(), 0);
}

void sound_manager::play_music(const std::string& key) {
   const auto music = _musics.find(key);
   if (music == _musics.end()) {
      throw std::out_of_range("Unknown music: " + key);
   }
   Mix_PlayMusic(music->second->music(), -1);
}

/** Removes and destroys all sounds from the store */
void sound_manager::clear(void) {
   _sounds.clear();
   _musics.clear();
}

} // namespace phony
