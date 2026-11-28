#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>
namespace phony {
struct audio_bus { float volume{1.0F}; float target_volume{1.0F}; float fade_seconds{}; bool muted{}; std::size_t voice_cap{32}; std::size_t active{}; };
struct audio_mixer_stats { std::size_t active_voices{}; std::size_t rejected_voices{}; };
struct audio_voice { std::string bus{"master"}; bool looping{}; float pan{}; float gain{1.0F}; };
struct audio_playlist { std::vector<std::string> tracks; std::size_t current{}; float crossfade_seconds{}; [[nodiscard]] const std::string* track() const noexcept { return tracks.empty() ? nullptr : &tracks[current % tracks.size()]; } [[nodiscard]] const std::string* advance() noexcept { if (!tracks.empty()) current = (current + 1) % tracks.size(); return track(); } };
// Backend-neutral policy. The existing SDL_mixer integration remains responsible
// for playback while this class gives games deterministic ownership and mixing.
class audio_mixer { public:
 audio_bus& bus(const std::string& name){return buses_[name];}
 [[nodiscard]] float gain(const std::string& name)const{if(const auto i=buses_.find(name);i!=buses_.end())return i->second.muted?0.0F:std::clamp(i->second.volume,0.0F,1.0F);return 1.0F;}
 [[nodiscard]] float pan(float listener_x,float source_x,float range)const noexcept{return range>0?std::clamp((source_x-listener_x)/range,-1.0F,1.0F):0.0F;}
 [[nodiscard]] float positional_gain(float distance,float maximum)const noexcept{return maximum>0?std::clamp(1.0F-distance/maximum,0.0F,1.0F):1.0F;}
 [[nodiscard]] bool acquire_voice(const std::string& name){auto& b=buses_[name];if(b.muted||b.active>=b.voice_cap){++stats_.rejected_voices;return false;}++b.active;++stats_.active_voices;return true;}
 [[nodiscard]] std::optional<std::size_t> play(audio_voice voice){if(!acquire_voice(voice.bus))return std::nullopt;voices_.push_back(std::move(voice));return voices_.size()-1;}
 void stop(std::size_t channel){if(channel>=voices_.size()||!voices_[channel])return;release_voice(voices_[channel]->bus);voices_[channel].reset();}
 void release_voice(const std::string& name){auto&b=buses_[name];if(b.active){--b.active;--stats_.active_voices;}}
 void fade(const std::string& name,float target,float seconds){auto&b=buses_[name];b.target_volume=std::clamp(target,0.0F,1.0F);b.fade_seconds=std::max(0.0F,seconds);if(seconds<=0)b.volume=b.target_volume;}
 void update(float dt){for(auto&[_,b]:buses_)if(b.fade_seconds>0){const auto step=std::min(dt/b.fade_seconds,1.0F);b.volume+=(b.target_volume-b.volume)*step;b.fade_seconds=std::max(0.0F,b.fade_seconds-dt);if(b.fade_seconds==0)b.volume=b.target_volume;}}
 void set_device(std::string device){device_=std::move(device);} [[nodiscard]] const std::string& device()const noexcept{return device_;}
 [[nodiscard]] std::vector<std::pair<std::string,float>> mixer_ui()const{std::vector<std::pair<std::string,float>> result;result.reserve(buses_.size());for(const auto&[name,value]:buses_)result.emplace_back(name,gain(name));return result;}
 [[nodiscard]] const audio_mixer_stats& stats()const noexcept{return stats_;}
 private:std::unordered_map<std::string,audio_bus>buses_;audio_mixer_stats stats_{};std::string device_;std::vector<std::optional<audio_voice>> voices_;}; }
