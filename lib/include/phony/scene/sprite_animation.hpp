#pragma once
#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace phony { struct sprite_frame { std::string region; float duration{}; std::string event; }; class sprite_clip { public: explicit sprite_clip(std::vector<sprite_frame> frames,bool loop=true):frames_(std::move(frames)),loop_(loop){if(frames_.empty())throw std::invalid_argument("sprite clip requires frames");for(const auto&f:frames_)if(f.duration<=0)throw std::invalid_argument("sprite frame duration must be positive");} void advance(float dt,const std::function<void(const std::string&)>& emit={}){if(finished_||dt<=0)return;elapsed_+=dt;while(elapsed_>=frames_[index_].duration){elapsed_-=frames_[index_].duration;if(!frames_[index_].event.empty()&&emit)emit(frames_[index_].event);if(++index_==frames_.size()){if(loop_)index_=0;else{index_=frames_.size()-1;finished_=true;break;}}}} [[nodiscard]] const sprite_frame& frame()const{return frames_[index_];} [[nodiscard]] bool finished()const noexcept{return finished_;} private:std::vector<sprite_frame> frames_;std::size_t index_{};float elapsed_{};bool loop_{},finished_{};};
struct sprite_cross_fade { const sprite_clip* from{}; const sprite_clip* to{}; float duration{}; float elapsed{}; [[nodiscard]] float to_weight()const noexcept{return duration<=0?1.0F:std::clamp(elapsed/duration,0.0F,1.0F);} void advance(float dt)noexcept{elapsed=std::min(duration,elapsed+std::max(0.0F,dt));} [[nodiscard]] bool finished()const noexcept{return to_weight()>=1.0F;} }; }
