#pragma once
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace phony {
struct render_pass { std::string name; std::vector<std::string> inputs; std::string output; int viewport_width{}; int viewport_height{}; bool clear{}; std::function<void()> execute; };
class render_pass_graph { public: void add(render_pass pass){if(pass.name.empty()||pass.output.empty()||!pass.execute)throw std::invalid_argument("render pass requires name, output, and execute callback");passes_.push_back(std::move(pass));} void execute(){for(auto&pass:passes_)pass.execute();} [[nodiscard]] const std::vector<render_pass>& passes()const noexcept{return passes_;} private:std::vector<render_pass> passes_;};
} // namespace phony
