#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <phony/fwk/math.hpp>
namespace phony {
struct particle { vec2 position{}, velocity{}; color tint{1.0F}; float age{}, lifetime{}; std::uint32_t frame{}; };
struct particle_curve { color start{1.0F}; color end{1.0F}; [[nodiscard]] color sample(float t) const noexcept { return glm::mix(start, end, std::clamp(t, 0.0F, 1.0F)); } };
struct particle_emitter_settings { std::size_t capacity{256}; float rate{}; float lifetime{1.0F}; vec2 velocity{}; vec2 velocity_jitter{}; bool local_space{}; std::uint32_t texture_frames{1}; particle_curve colour{}; };
class particle_emitter {
 public:
   explicit particle_emitter(std::uint32_t seed=1, particle_emitter_settings settings={}):state_(seed?seed:1),settings_(settings) { if(!settings_.capacity||settings_.lifetime<=0||!settings_.texture_frames) throw std::invalid_argument("invalid particle emitter settings"); particles_.reserve(settings_.capacity); }
   void set_origin(vec2 value) noexcept { origin_=value; }
   void burst(std::size_t count,vec2 origin,float lifetime,vec2 velocity) { if(lifetime<=0) throw std::invalid_argument("particle lifetime must be positive"); for(std::size_t i=0;i<count;++i)spawn(origin,lifetime,velocity); }
   void update(float dt) { if(dt<=0)return; rate_+=settings_.rate*dt; const auto count=static_cast<std::size_t>(rate_);rate_-=static_cast<float>(count);for(std::size_t i=0;i<count;++i)spawn(origin_,settings_.lifetime,settings_.velocity);for(auto&p:particles_){p.age+=dt;p.position+=p.velocity*dt;p.tint=settings_.colour.sample(p.age/p.lifetime);p.frame=std::min(settings_.texture_frames-1,static_cast<std::uint32_t>((p.age/p.lifetime)*settings_.texture_frames));}particles_.erase(std::remove_if(particles_.begin(),particles_.end(),[](const auto&p){return p.age>=p.lifetime;}),particles_.end()); }
   void sort_back_to_front(){std::stable_sort(particles_.begin(),particles_.end(),[](const auto&a,const auto&b){return a.position.y>b.position.y;});}
   [[nodiscard]] const std::vector<particle>& particles()const noexcept{return particles_;} [[nodiscard]] std::size_t capacity()const noexcept{return settings_.capacity;}
 private:
   void spawn(vec2 origin,float lifetime,vec2 velocity){if(particles_.size()>=settings_.capacity)return;const vec2 jitter{(random()-.5F)*2*settings_.velocity_jitter.x,(random()-.5F)*2*settings_.velocity_jitter.y};particles_.push_back({settings_.local_space?vec2{}:origin,velocity+jitter,settings_.colour.start,0,lifetime,0});}
   [[nodiscard]] float random()noexcept{state_=state_*1664525U+1013904223U;return static_cast<float>(state_>>8U)/16777216.0F;} std::uint32_t state_;particle_emitter_settings settings_;vec2 origin_{};float rate_{};std::vector<particle> particles_;
}; }
