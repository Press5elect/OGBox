/*
 * PS5 Vulkan Template - what every sample may include, at file scope.
 *
 * Each sample is compiled inside a namespace of its own (wrap.cpp.in), so two
 * samples' classes of the same name (VulkanExample, Vertex...) stay apart in
 * one title. A header first included inside that namespace would land in it:
 * every header a sample includes is included here first, where its include
 * guard then keeps it.
 *
 * Copyright (C) 2026 Mihawk
 *
 * This code is licensed under the MIT license (MIT) (http://opensource.org/licenses/MIT)
 */
#pragma once

#include <algorithm>
#include <array>
#include <assert.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <format>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <math.h>
#include <memory>
#include <mutex>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

// OGBox 0.1.14: ImVec2 arithmetic and ImGui's internals for the game list's navigation (the
// program's source is compiled inside a namespace: src/wrap.cpp.in)
#define IMGUI_DEFINE_MATH_OPERATORS
#include "vulkanexamplebase.h"
#include "imgui_internal.h"
#include "VulkanglTFModel.h"
#include "VulkanRaytracingSample.h"
#include "VulkanFrameBuffer.hpp"
#include "frustum.hpp"
#include "tiny_gltf.h"
#include <imgui.h>
#include <ktx.h>
#include <ktxvulkan.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// OGBox 0.1.26: the settings (a C++ namespace of OGBox's own: at file scope, not the sample's)
#include "ogbox_news.h"
#include "ogbox_settings.h"
// OGBox 0.1.45: the game list's database, covers and history; the covers' textures
#include "ogbox_library.h"
#include "ogbox_storage.h"
#include "ogbox_saves.h"
#include "ogbox_resign.h"
#include "ogbox_ui.h"         // OGBox 0.0.3: the menus' look
#include "ogbox_shares.h"     // ... the network shares the settings edit
#include "ogbox_pad.h"        // the DualSense as an Xbox controller (Settings > Controller)
#include "ogbox_framegen.h"   // OGBox 0.0.7: frame generation
#include "ogbox_intro.h"      // OGBox 0.0.9: the startup video
#include "ogbox_take.h"       // OGBox 1.0.4: the frame handoff of two devices, not waited for
#include "framegen/ps5_framegen_pacer.h"
#include "platform/ps5_keyboard.h"
// OGBox 0.0.1: the updater (Crux2's), at file scope too
#include "platform/ps5_update.h"
#include "platform/ps5_update_net.h"
#include "ogbox_fixes_fetch.h"   // OGBox 1.0.2: game fixes from GitHub at start
#include "platform/ps5_drive.h"   // OGBox 1.1.9: Xbox discs in a disc drive
#include "platform/ps5_broker.h"   // OGBox 1.0.4: the write broker and the storage write test
#include "platform/ps5_wbremote.h" // OGBox 1.0.4: the cache drives' writes through it
#include "VulkanTexture.h"
#include <cctype>
#include <cfloat>

// The UI module's glue and, through it, the kit's headers (ps5/ui/, when the
// title has it)
#if defined(PS5_UI)
#include "kit.hpp"
#endif
