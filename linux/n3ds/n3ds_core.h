// GPL-3.0. The desktop host's way into Azahar (3DS games): boot a cart on the caller's thread, run it a frame at a time,
// hand both screens back as ARGB pixels, and take buttons, the circle pad and the stylus. The Android app's
// n3ds/src/main/cpp/pk_n3ds_jni.cpp, for an SDL host that draws with its own renderer: Azahar draws with OpenGL on a
// hidden window of ours (or with its software renderer, where there's no OpenGL), and each frame's two screens are read
// back for the host to place. Everything runs on one thread, so memory reads and states happen between two frames.
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

struct native3ds_bridge;  // ../native3ds_bridge.h (NATIVE 3DS)

namespace n3ds {

// The 3DS buttons as Azahar's Settings::NativeButton bits.
enum Button : uint32_t {
  BTN_A = 1u << 0, BTN_B = 1u << 1, BTN_X = 1u << 2, BTN_Y = 1u << 3,
  BTN_UP = 1u << 4, BTN_DOWN = 1u << 5, BTN_LEFT = 1u << 6, BTN_RIGHT = 1u << 7,
  BTN_L = 1u << 8, BTN_R = 1u << 9, BTN_START = 1u << 10, BTN_SELECT = 1u << 11,
  BTN_ZL = 1u << 14, BTN_ZR = 1u << 15, BTN_HOME = 1u << 16,
};

// The 3DS's own screen sizes; frames come at these times the resolution factor.
constexpr int TOP_W = 400, TOP_H = 240, BOTTOM_W = 320, BOTTOM_H = 240;

enum class Renderer { OpenGL, Software };

struct Options {
  std::filesystem::path userDir;  // Azahar's user folder: its emulated SD card and NAND, config, shader caches
  Renderer renderer = Renderer::OpenGL;
  int resolution = 1;  // 1 = the 3DS's own; OpenGL only
};

class Core {
 public:
  virtual ~Core() = default;
  // Boots the cart; false with the reason (an encrypted cart, no OpenGL 4.3, ...). One game at a time per process.
  virtual bool boot(const std::string& path, std::string& err) = 0;
  // Runs the game until its next frame; false once it stopped (err says why when it wasn't asked to).
  virtual bool runFrame(std::string& err) = 0;
  // The last frame's screens, ARGB, top row first: 0 the top screen, 1 the touch screen.
  virtual const uint32_t* frame(int screen, int& w, int& h) const = 0;
  virtual void setButtons(uint32_t bits) = 0;
  // The circle pad, -1..1 each way, up positive.
  virtual void setStick(float x, float y) = 0;
  // The stylus on the touch screen, in its own pixels (0..319, 0..239).
  virtual void setTouch(int x, int y, bool down) = 0;
  // Percent of real time; 0 = as fast as it goes.
  virtual void setSpeed(int percent) = 0;
  virtual void setVolume(float v) = 0;
  // A state of the running game; false when the game is busy with work a state can't hold (try again a moment later).
  virtual bool saveState(std::vector<uint8_t>& out, std::string& err) = 0;
  virtual bool loadState(const std::vector<uint8_t>& data, std::string& err) = 0;
  // The game's memory, as the game sees it; false for an address it hasn't mapped.
  virtual bool read(uint32_t addr, void* out, uint32_t size) = 0;
  virtual bool write(uint32_t addr, const void* data, uint32_t size) = 0;
  // A change to the game's own code (SHINY ODDS, n3ds_shiny.h): written, and what the CPU kept of it dropped so the
  // next run takes it. False where the game's code isn't ARM in that memory (NATIVE 3DS).
  virtual bool patchCode(uint32_t, const void*, uint32_t) { return false; }
  virtual uint64_t titleId() const = 0;
  virtual uint64_t frames() const = 0;
  // The game's frames a second (Azahar's measure).
  virtual double gameFps() const = 0;
  virtual const char* rendererName() const = 0;
};

// A path as UTF-8, the way Azahar takes paths on every system.
inline std::string utf8(const std::filesystem::path& p) {
  const auto s = p.u8string();
  return std::string(s.begin(), s.end());
}

std::unique_ptr<Core> create_core(const Options& options);

// PLAYER: NATIVE 3DS inside the window (n3ds_native.cpp): the game 3dsrecomp built, on Zakuro's console through the
// bridge (../native3ds_bridge.h), loaded by the caller. LIBRARY is the built game, DATA Zakuro's folder (the game's
// save is DATA/user/savedata/<title id>/main), LOG Zakuro's log.
struct NativeOptions {
  const ::native3ds_bridge* bridge = nullptr;
  std::string library, data, log;
  bool gpu = true;     // the 3D on the GPU through Vulkan (software where it can't)
  int resolution = 1;  // on the GPU only
};
std::unique_ptr<Core> create_native_core(const NativeOptions& options);

// "<status>": Azahar's loader's verdict on a file without booting it (0 = it reads, 8 = encrypted, ...), -1 when no
// loader knows the file at all.
int probe(const std::string& path, uint64_t& titleId, std::string& title);

}  // namespace n3ds
