#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include <phony/fwk/math.hpp>

namespace phony {
enum class image_format { r8, rgba8 };
class image {
 public:
 image(std::uint32_t width,std::uint32_t height,image_format format=image_format::rgba8):width_(width),height_(height),format_(format),pixels_(static_cast<std::size_t>(width)*height*(format==image_format::r8?1U:4U)){if(!width||!height)throw std::invalid_argument("image dimensions must be positive");}
 [[nodiscard]] std::uint32_t width()const noexcept{return width_;} [[nodiscard]] std::uint32_t height()const noexcept{return height_;} [[nodiscard]] image_format format()const noexcept{return format_;}
 [[nodiscard]] color pixel(std::uint32_t x,std::uint32_t y)const{const auto i=(static_cast<std::size_t>(y)*width_+x)*(format_==image_format::r8?1U:4U);if(format_==image_format::r8){const auto v=std::to_integer<unsigned char>(pixels_.at(i))/255.0F;return {v,v,v,1};}return {std::to_integer<unsigned char>(pixels_.at(i))/255.0F,std::to_integer<unsigned char>(pixels_.at(i+1))/255.0F,std::to_integer<unsigned char>(pixels_.at(i+2))/255.0F,std::to_integer<unsigned char>(pixels_.at(i+3))/255.0F};}
 void set_pixel(std::uint32_t x,std::uint32_t y,color value){const auto i=(static_cast<std::size_t>(y)*width_+x)*(format_==image_format::r8?1U:4U);const auto pack=[](float v){return static_cast<std::byte>(static_cast<unsigned char>(std::clamp(v,0.0F,1.0F)*255.0F+0.5F));};if(format_==image_format::r8)pixels_.at(i)=pack(value.r);else{pixels_.at(i)=pack(value.r);pixels_.at(i+1)=pack(value.g);pixels_.at(i+2)=pack(value.b);pixels_.at(i+3)=pack(value.a);}}
 void remap(float low,float high){if(high<=low)throw std::invalid_argument("invalid image remap range");for(std::uint32_t y=0;y<height_;++y)for(std::uint32_t x=0;x<width_;++x){auto p=pixel(x,y);p=glm::clamp((p-color(low))/ (high-low),color(0),color(1));set_pixel(x,y,p);}}
 private:std::uint32_t width_{},height_{};image_format format_{};std::vector<std::byte> pixels_;
};
[[nodiscard]] inline image checker_image(std::uint32_t width,std::uint32_t height,std::uint32_t cell,color first,color second){if(cell==0)throw std::invalid_argument("checker cell size must be positive");image output(width,height);for(std::uint32_t y=0;y<height;++y)for(std::uint32_t x=0;x<width;++x)output.set_pixel(x,y,((x/cell+y/cell)&1U)?second:first);return output;}
[[nodiscard]] inline bool images_close(const image& left,const image& right,float tolerance){if(left.width()!=right.width()||left.height()!=right.height()||left.format()!=right.format())return false;for(std::uint32_t y=0;y<left.height();++y)for(std::uint32_t x=0;x<left.width();++x)if(glm::distance(left.pixel(x,y),right.pixel(x,y))>tolerance)return false;return true;}
class seeded_noise {
 public:
 explicit seeded_noise(std::uint32_t seed = 0) : seed_(seed) {}
 [[nodiscard]] float value(float x, float y) const noexcept { const auto h=[this](int a,int b){std::uint32_t n=static_cast<std::uint32_t>(a)*0x9E3779B9U^static_cast<std::uint32_t>(b)*0x85EBCA6BU^seed_;n^=n>>16U;n*=0x7FEB352DU;n^=n>>15U;return (n&0xFFFFFFU)/8388607.5F-1.0F;};const int ix=static_cast<int>(std::floor(x)),iy=static_cast<int>(std::floor(y));const float fx=x-ix,fy=y-iy,u=fx*fx*(3-2*fx),v=fy*fy*(3-2*fy);return std::lerp(std::lerp(h(ix,iy),h(ix+1,iy),u),std::lerp(h(ix,iy+1),h(ix+1,iy+1),u),v); }
 [[nodiscard]] float fbm(float x,float y,int octaves=4,float lacunarity=2,float gain=.5F) const noexcept { float result{}, amplitude=1, normal=0; for(int i=0;i<octaves;++i){result+=value(x,y)*amplitude;normal+=amplitude;x*=lacunarity;y*=lacunarity;amplitude*=gain;}return normal>0?result/normal:0; }
 private: std::uint32_t seed_{};
};
class height_field { public: height_field(std::uint32_t width,std::uint32_t height):width_(width),height_(height),values_(static_cast<std::size_t>(width)*height){if(!width||!height)throw std::invalid_argument("height field dimensions must be positive");} [[nodiscard]] float& at(std::uint32_t x,std::uint32_t y){return values_.at(static_cast<std::size_t>(y)*width_+x);} [[nodiscard]] float at(std::uint32_t x,std::uint32_t y)const{return values_.at(static_cast<std::size_t>(y)*width_+x);} [[nodiscard]] std::uint32_t width()const noexcept{return width_;} [[nodiscard]] std::uint32_t height()const noexcept{return height_;} void clamp(float low,float high){for(auto&v:values_)v=std::clamp(v,low,high);} private:std::uint32_t width_{},height_{};std::vector<float> values_;};
} // namespace phony
