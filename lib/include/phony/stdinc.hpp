
#ifndef PHONY_STDINC_HPP

#define PHONY_STDINC_HPP

extern "C" {
#include <SDL.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>

#include <GL/gl.h>
#include <GL/glu.h>
}

#include <cstring>
#include <cstdint>
#include <memory>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <future>
#include <algorithm>
#include <array>
#include <chrono>
#include <exception>
#include <stdexcept>
#include <vector>
#include <sstream>
#include <stop_token>
#include <iterator>
#include <limits>
#include <functional>
#include <thread>

#include <glm/glm.hpp>

#include <lua.hpp>

#include "fwk/scene.hpp"
#include "fwk/gstate.hpp"
#include "fwk/gstatea.hpp"
#include "fwk/estate.hpp"
#include "fwk/stmgr.hpp"
#include "fwk/game.hpp"
#include "fwk/mgrbase.hpp"
#include "fwk/tmgr.hpp"
#include "fwk/smgr.hpp"

#include "util/strutil.hpp"
#include "util/timer.hpp"
#include "util/tweener.hpp"
#include "util/camera.hpp"
#include "util/perlin.hpp"
#include "util/lscape.hpp"
#include "util/prim.hpp"
#include "util/tga.hpp"
#include "util/luaconf.hpp"
#include "util/rgba.hpp"
#include "util/light.hpp"
#include "util/text.hpp"

#endif // PHONY_STDINC_HPP
