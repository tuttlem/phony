#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <phony/fwk/math.hpp>

namespace phony {

struct collision_filter { std::uint32_t layer{1}; std::uint32_t mask{~0U}; };
[[nodiscard]] constexpr bool collides(collision_filter left, collision_filter right) noexcept {
   return (left.layer & right.mask) != 0U && (right.layer & left.mask) != 0U;
}
struct collision_contact { std::uint32_t first{}; std::uint32_t second{}; vec2 normal{}; float penetration{}; };

class spatial_hash {
 public:
   explicit spatial_hash(float cell_size) : cell_size_(cell_size) { if (cell_size <= 0.0F) throw std::invalid_argument("spatial hash cell size must be positive"); }
   void clear() { cells_.clear(); }
   void insert(std::uint32_t id, const aabb2& bounds) {
      const auto min_x = static_cast<int>(std::floor(bounds.minimum.x / cell_size_)), max_x = static_cast<int>(std::floor(bounds.maximum.x / cell_size_));
      const auto min_y = static_cast<int>(std::floor(bounds.minimum.y / cell_size_)), max_y = static_cast<int>(std::floor(bounds.maximum.y / cell_size_));
      for (int y = min_y; y <= max_y; ++y) for (int x = min_x; x <= max_x; ++x) cells_[key(x, y)].push_back(id);
   }
   [[nodiscard]] std::vector<std::uint32_t> query(const aabb2& bounds) const {
      std::unordered_set<std::uint32_t> unique;
      const auto min_x = static_cast<int>(std::floor(bounds.minimum.x / cell_size_)), max_x = static_cast<int>(std::floor(bounds.maximum.x / cell_size_));
      const auto min_y = static_cast<int>(std::floor(bounds.minimum.y / cell_size_)), max_y = static_cast<int>(std::floor(bounds.maximum.y / cell_size_));
      for (int y = min_y; y <= max_y; ++y) for (int x = min_x; x <= max_x; ++x) if (const auto found = cells_.find(key(x, y)); found != cells_.end()) unique.insert(found->second.begin(), found->second.end());
      return {unique.begin(), unique.end()};
   }
 private:
   [[nodiscard]] static std::int64_t key(int x, int y) noexcept { return (static_cast<std::int64_t>(x) << 32U) ^ static_cast<std::uint32_t>(y); }
   float cell_size_{};
   std::unordered_map<std::int64_t, std::vector<std::uint32_t>> cells_;
};

// The grid broad phase deliberately stays simple until profiling demonstrates
// a need for a tree. IDs returned by this helper are candidates, not contacts.
using grid_broad_phase = spatial_hash;

struct grid_point { int x{}; int y{}; friend bool operator==(grid_point, grid_point) = default; };
[[nodiscard]] inline std::vector<grid_point> bresenham_line(grid_point from, grid_point to) { std::vector<grid_point> result; int dx=std::abs(to.x-from.x),sx=from.x<to.x?1:-1,dy=-std::abs(to.y-from.y),sy=from.y<to.y?1:-1,error=dx+dy; for(;;){result.push_back(from);if(from==to)break;const int twice=2*error;if(twice>=dy){error+=dy;from.x+=sx;}if(twice<=dx){error+=dx;from.y+=sy;}}return result; }
struct grid_point_hash { std::size_t operator()(grid_point value) const noexcept { return static_cast<std::size_t>((static_cast<std::int64_t>(value.x) << 32U) ^ static_cast<std::uint32_t>(value.y)); } };
struct grid_path_options { bool diagonal{}; float cardinal_cost{1.0F}; float diagonal_cost{1.41421356F}; std::function<float(grid_point)> heuristic{}; };

[[nodiscard]] inline std::vector<grid_point> find_grid_path(grid_point start, grid_point goal, const std::function<bool(grid_point)>& passable, grid_path_options options = {}) {
   struct node { float score; grid_point point; bool operator<(const node& other) const noexcept { return score > other.score; } };
   const auto heuristic = options.heuristic ? options.heuristic : [goal](grid_point point) { return static_cast<float>(std::abs(point.x - goal.x) + std::abs(point.y - goal.y)); };
   std::priority_queue<node> open; std::unordered_map<grid_point, float, grid_point_hash> cost; std::unordered_map<grid_point, grid_point, grid_point_hash> parent;
   open.push({heuristic(start), start}); cost[start] = 0.0F;
   const std::array<grid_point, 8> directions = {{{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}};
   while (!open.empty()) {
      const auto current = open.top().point; open.pop();
      if (current == goal) { std::vector<grid_point> path{goal}; while (path.back() != start) path.push_back(parent.at(path.back())); std::reverse(path.begin(), path.end()); return path; }
      for (std::size_t i = 0; i < directions.size(); ++i) { if (i >= 4 && !options.diagonal) break; const auto next = grid_point{current.x + directions[i].x, current.y + directions[i].y}; if (!passable(next)) continue; const auto next_cost = cost[current] + (i < 4 ? options.cardinal_cost : options.diagonal_cost); if (!cost.contains(next) || next_cost < cost[next]) { cost[next] = next_cost; parent[next] = current; open.push({next_cost + heuristic(next), next}); } }
   }
   return {};
}

[[nodiscard]] inline std::vector<grid_point> smooth_grid_path(const std::vector<grid_point>& path,
                                                                const std::function<bool(grid_point)>& passable) {
   if (path.size() < 3) return path;
   std::vector<grid_point> result{path.front()};
   std::size_t anchor = 0;
   while (anchor + 1 < path.size()) {
      std::size_t next = path.size() - 1;
      for (; next > anchor + 1; --next) {
         const auto line = bresenham_line(path[anchor], path[next]);
         if (std::all_of(line.begin(), line.end(), passable)) break;
      }
      result.push_back(path[next]); anchor = next;
   }
   return result;
}

class flow_field {
 public:
   void build(grid_point goal, int width, int height, const std::function<float(grid_point)>& cost) {
      if (width <= 0 || height <= 0) throw std::invalid_argument("flow field dimensions must be positive");
      width_ = width; height_ = height; goal_ = goal; integration_.assign(static_cast<std::size_t>(width) * height, std::numeric_limits<float>::infinity());
      if (!inside(goal)) return;
      struct node { float cost; grid_point point; bool operator<(const node& other) const noexcept { return cost > other.cost; } };
      std::priority_queue<node> open; integration_[index(goal)] = 0.0F; open.push({0.0F, goal});
      constexpr std::array<grid_point, 4> directions{{{1,0},{-1,0},{0,1},{0,-1}}};
      while (!open.empty()) { const auto current = open.top(); open.pop(); if (current.cost != integration_[index(current.point)]) continue;
         for (const auto direction : directions) { const grid_point next{current.point.x + direction.x, current.point.y + direction.y}; if (!inside(next)) continue;
            const float step = cost(next); if (!std::isfinite(step) || step < 0.0F) continue; const float candidate = current.cost + step;
            if (candidate < integration_[index(next)]) { integration_[index(next)] = candidate; open.push({candidate, next}); }
         }
      }
   }
   [[nodiscard]] vec2 direction(grid_point point) const noexcept {
      if (!inside(point) || !std::isfinite(integration_[index(point)])) return {};
      constexpr std::array<grid_point, 4> directions{{{1,0},{-1,0},{0,1},{0,-1}}}; float best = integration_[index(point)]; vec2 answer{};
      for (const auto delta : directions) { const grid_point next{point.x + delta.x, point.y + delta.y}; if (inside(next) && integration_[index(next)] < best) { best = integration_[index(next)]; answer = {static_cast<float>(delta.x), static_cast<float>(delta.y)}; } }
      return answer;
   }
 private:
   [[nodiscard]] bool inside(grid_point point) const noexcept { return point.x >= 0 && point.y >= 0 && point.x < width_ && point.y < height_; }
   [[nodiscard]] std::size_t index(grid_point point) const noexcept { return static_cast<std::size_t>(point.y * width_ + point.x); }
   int width_{}; int height_{}; grid_point goal_{}; std::vector<float> integration_;
};

} // namespace phony
