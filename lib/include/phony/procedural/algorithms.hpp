#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <queue>
#include <random>
#include <unordered_set>
#include <vector>

#include <phony/fwk/navigation.hpp>

namespace phony {

[[nodiscard]] inline std::vector<grid_point> supercover_line(grid_point a, grid_point b) {
   std::vector<grid_point> out{{a}}; const int dx = b.x - a.x, dy = b.y - a.y;
   const int nx = std::abs(dx), ny = std::abs(dy), sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
   int ix = 0, iy = 0; while (ix < nx || iy < ny) { if ((1 + 2 * ix) * ny == (1 + 2 * iy) * nx) { a.x += sx; a.y += sy; ++ix; ++iy; } else if ((1 + 2 * ix) * ny < (1 + 2 * iy) * nx) { a.x += sx; ++ix; } else { a.y += sy; ++iy; } out.push_back(a); } return out;
}
[[nodiscard]] inline std::vector<grid_point> flood_fill(grid_point start, const std::function<bool(grid_point)>& passable) {
   std::vector<grid_point> out; if (!passable(start)) return out; std::queue<grid_point> open; std::unordered_set<grid_point, grid_point_hash> seen; open.push(start); seen.insert(start);
   constexpr grid_point directions[]{{1,0},{-1,0},{0,1},{0,-1}}; while (!open.empty()) { const auto p = open.front(); open.pop(); out.push_back(p); for (const auto d : directions) { const grid_point n{p.x+d.x,p.y+d.y}; if (passable(n) && seen.insert(n).second) open.push(n); } } return out;
}
[[nodiscard]] inline std::vector<grid_point> roguelike_fov(grid_point origin, int radius, const std::function<bool(grid_point)>& transparent) {
   std::vector<grid_point> visible; if (radius < 0) return visible; for (int y=-radius;y<=radius;++y) for (int x=-radius;x<=radius;++x) { grid_point p{origin.x+x,origin.y+y}; if (x*x+y*y > radius*radius) continue; bool clear=true; auto line=supercover_line(origin,p); for (std::size_t i=1;i+1<line.size();++i) if (!transparent(line[i])) {clear=false;break;} if(clear) visible.push_back(p); } return visible;
}
[[nodiscard]] inline std::vector<vec2> poisson_disc(float width, float height, float minimum_distance, std::uint32_t seed, std::size_t attempts=30) {
   if(width<=0||height<=0||minimum_distance<=0) return {}; std::mt19937 rng(seed); std::uniform_real_distribution<float> ux(0,width),uy(0,height),ua(0,2*pi),ur(minimum_distance,2*minimum_distance); std::vector<vec2> points{{ux(rng),uy(rng)}}; std::vector<vec2> active=points;
   while(!active.empty()){std::uniform_int_distribution<std::size_t> choose(0,active.size()-1);const auto base=active[choose(rng)];bool found=false;for(std::size_t i=0;i<attempts;++i){const auto p=base+vec2(std::cos(ua(rng)),std::sin(ua(rng)))*ur(rng);if(p.x<0||p.y<0||p.x>=width||p.y>=height)continue;bool valid=true;for(auto q:points)if(glm::dot(p-q,p-q)<minimum_distance*minimum_distance){valid=false;break;}if(valid){points.push_back(p);active.push_back(p);found=true;break;}}if(!found)active.erase(active.begin()+static_cast<std::ptrdiff_t>(choose(rng)));}return points;
}
[[nodiscard]] inline float halton(std::uint32_t index, std::uint32_t base) noexcept { float result{},f=1.0F; while(index){f/=static_cast<float>(base);result+=f*static_cast<float>(index%base);index/=base;}return result; }
[[nodiscard]] inline vec2 hammersley(std::uint32_t index,std::uint32_t count) noexcept { return {static_cast<float>(index)/static_cast<float>(std::max(count,1U)),halton(index,2)}; }

struct grid_region { grid_point minimum{}; grid_point maximum{}; };
[[nodiscard]] inline std::vector<grid_region> bsp_rooms(grid_region root,int minimum_size,std::uint32_t seed) { std::mt19937 rng(seed);std::vector<grid_region> work{root},out;while(!work.empty()){auto r=work.back();work.pop_back();const int w=r.maximum.x-r.minimum.x,h=r.maximum.y-r.minimum.y;if((w<minimum_size*2&&h<minimum_size*2)||w<=minimum_size||h<=minimum_size){out.push_back(r);continue;}const bool split=(w>h)||(w==h&&(rng()&1U));if(split){const int at=r.minimum.x+minimum_size+static_cast<int>(rng()%static_cast<unsigned>(std::max(1,w-minimum_size*2+1)));work.push_back({r.minimum,{at,r.maximum.y}});work.push_back({{at,r.minimum.y},r.maximum});}else{const int at=r.minimum.y+minimum_size+static_cast<int>(rng()%static_cast<unsigned>(std::max(1,h-minimum_size*2+1)));work.push_back({r.minimum,{r.maximum.x,at}});work.push_back({{r.minimum.x,at},r.maximum});}}return out; }
[[nodiscard]] inline std::vector<grid_point> random_walk_dungeon(grid_point start,std::size_t steps,std::uint32_t seed){std::mt19937 rng(seed);std::vector<grid_point> out{start};for(std::size_t i=0;i<steps;++i){constexpr grid_point d[]{{1,0},{-1,0},{0,1},{0,-1}};const auto v=d[rng()%4U];start={start.x+v.x,start.y+v.y};out.push_back(start);}return out;}
[[nodiscard]] inline std::vector<std::array<vec2,2>> marching_squares(const std::vector<float>& field,int width,int height,float iso=0.5F){std::vector<std::array<vec2,2>> out;if(width<2||height<2||field.size()<static_cast<std::size_t>(width*height))return out;for(int y=0;y<height-1;++y)for(int x=0;x<width-1;++x){const auto at=[&](int xx,int yy){return field[static_cast<std::size_t>(yy*width+xx)]>=iso;};const int c=(at(x,y)?1:0)|(at(x+1,y)?2:0)|(at(x+1,y+1)?4:0)|(at(x,y+1)?8:0);if(c!=0&&c!=15)out.push_back({vec2(x+.5F,y),vec2(x+.5F,y+1)});}return out;}
inline void thermal_erode(std::vector<float>& heights,int width,int height,float talus,float rate,int iterations){if(width<3||height<3)return;for(int k=0;k<iterations;++k)for(int y=1;y<height-1;++y)for(int x=1;x<width-1;++x){auto&i=heights[static_cast<std::size_t>(y*width+x)];const std::size_t n=static_cast<std::size_t>(y*width+x+1);const float d=i-heights[n];if(d>talus){const float moved=(d-talus)*std::clamp(rate,0.0F,.5F);i-=moved;heights[n]+=moved;}}}
[[nodiscard]] inline std::vector<std::uint8_t> cellular_cave(int width,int height,std::uint32_t seed,float fill=.45F,int iterations=4){std::mt19937 rng(seed);std::bernoulli_distribution chance(fill);std::vector<std::uint8_t>a(static_cast<std::size_t>(width*height));for(auto&v:a)v=chance(rng);for(int k=0;k<iterations;++k){auto b=a;for(int y=0;y<height;++y)for(int x=0;x<width;++x){int n{};for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if(dx||dy){const int xx=x+dx,yy=y+dy;n+=(xx<0||yy<0||xx>=width||yy>=height)?1:a[static_cast<std::size_t>(yy*width+xx)];}b[static_cast<std::size_t>(y*width+x)]=n>=5;}a.swap(b);}return a;}

} // namespace phony
