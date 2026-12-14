// GPL-3.0. See n3ds_core.h. PLAYER: NATIVE 3DS inside the window: a Core on Zakuro's console through the bridge
// (../native3ds_bridge.h), the game 3dsrecomp built, so the 3DS loop (layouts, ONE SCREEN's strip, the companion,
// states, hotkeys) runs it as it runs Azahar. The bridge runs a frame as fast as it can and hands its sound over: the
// pace (100% or FF SPEED) and the sound device are this file's, where Azahar has its own frame limiter and cubeb.
#include "n3ds_core.h"

#include <SDL.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

extern "C" {
#include "../native3ds_bridge.h"
}

namespace n3ds {
namespace {

// One 3DS frame: 4481136 of the console's 268111856 cycles a second (about 59.83 a second).
constexpr auto FRAME_TIME = std::chrono::nanoseconds(4481136LL * 1000000000LL / 268111856LL);
// Behind by more than this (a pause, a slow frame), the pace starts over instead of running fast to catch up.
constexpr auto CATCH_UP = std::chrono::milliseconds(200);

class NativeCore final : public Core {
 public:
  explicit NativeCore(const NativeOptions& o) : options(o) { options.resolution = std::clamp(options.resolution, 1, 10); }
  ~NativeCore() override {
    if (audio) SDL_CloseAudioDevice(audio);
    if (console) {
      b().flush(console);
      b().destroy(console);
    }
  }

  bool boot(const std::string& path, std::string& err) override {
    if (!options.bridge) return err = "No bridge", false;
    char why[600] = "";
    console = b().create(path.c_str(), options.library.c_str(), options.data.c_str(), options.log.c_str(),
                         options.gpu ? NATIVE3DS_GPU : 0u, uint32_t(options.resolution), why, sizeof why);
    if (!console) return err = why[0] ? why : "The game didn't start", false;
    programId = b().title(console);
    onGpu = b().gpu(console) != 0;
    for (int i = 0; i < 2; i++) {
      const int w = (i ? BOTTOM_W : TOP_W) * scale(), h = (i ? BOTTOM_H : TOP_H) * scale();
      pixels[i].assign(size_t(w) * h, 0xFF000000u);
      sizes[i][0] = w, sizes[i][1] = h;
    }
    // The console's own rate; SDL converts it for the device.
    SDL_AudioSpec want{}, have{};
    want.freq = int(b().audio_rate() + 0.5);
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    if (SDL_WasInit(SDL_INIT_AUDIO) || SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
      audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (audio) SDL_PauseAudioDevice(audio, 0);
    else std::fprintf(stderr, "3DS native: no sound (%s)\n", SDL_GetError());
    std::fprintf(stderr, "3DS: running %016llx natively on %s\n", (unsigned long long)programId, rendererName());
    next = std::chrono::steady_clock::now();
    fpsSince = next;
    return true;
  }

  bool runFrame(std::string& err) override {
    if (!console) return false;
    b().input(console, hidBits(), stickX, stickY, touching, uint32_t(touchX), uint32_t(touchY));
    const int r = b().frame(console);
    if (r != NATIVE3DS_FRAME) {
      // QUIT: the game closed itself (a normal end); anything else says why
      if (r != NATIVE3DS_QUIT) err = std::string("The 3DS game stopped: ") + b().error(console);
      return false;
    }
    frameCount++;
    for (int i = 0; i < 2; i++) {
      uint32_t w = 0, h = 0;
      const uint8_t* rgba = b().screen(console, i, &w, &h);
      if (!rgba || !w || !h) continue;
      pixels[i].resize(size_t(w) * h);
      native3ds_rgba_to_argb(rgba, pixels[i].data(), pixels[i].size());
      sizes[i][0] = int(w), sizes[i][1] = int(h);
    }
    sound();
    pace();
    return true;
  }

  const uint32_t* frame(int screen, int& w, int& h) const override {
    screen = std::clamp(screen, 0, 1);
    w = sizes[screen][0], h = sizes[screen][1];
    return pixels[screen].data();
  }

  void setButtons(uint32_t bits) override { buttons = bits; }
  void setStick(float x, float y) override { stickX = std::clamp(x, -1.f, 1.f), stickY = std::clamp(y, -1.f, 1.f); }
  void setTouch(int x, int y, bool down) override {
    touchX = std::clamp(x, 0, BOTTOM_W - 1), touchY = std::clamp(y, 0, BOTTOM_H - 1);
    touching = down;
  }
  void setSpeed(int percent) override {
    if (percent != speed) next = std::chrono::steady_clock::now();
    speed = std::max(percent, 0);
  }
  void setVolume(float v) override { volume = std::clamp(v, 0.f, 1.f); }

  bool saveState(std::vector<uint8_t>& out, std::string& err) override {
    if (!console) return err = "No 3DS game is running", false;
    size_t n = 0;
    const uint8_t* bytes = b().save_state(console, &n);
    if (!bytes) return err = b().error(console), false;
    out.assign(bytes, bytes + n);
    return true;
  }
  bool loadState(const std::vector<uint8_t>& data, std::string& err) override {
    if (!console) return err = "No 3DS game is running", false;
    if (!b().load_state(console, data.data(), data.size())) return err = b().error(console), false;
    next = std::chrono::steady_clock::now();
    return true;
  }
  bool read(uint32_t addr, void* out, uint32_t size) override {
    return console && size && b().read(console, addr, out, size) == size;
  }
  bool write(uint32_t addr, const void* data, uint32_t size) override {
    return console && size && b().write(console, addr, data, size) == size;
  }
  uint64_t titleId() const override { return programId; }
  uint64_t frames() const override { return frameCount; }
  double gameFps() const override { return fps; }
  const char* rendererName() const override {
    return onGpu ? "native code (Zakuro, Vulkan)" : "native code (Zakuro, software)";
  }

 private:
  const native3ds_bridge& b() const { return *options.bridge; }
  int scale() const { return options.gpu ? options.resolution : 1; }

  // The frontend's buttons are Azahar's bits; the bridge takes the console's own (its HID pad).
  uint32_t hidBits() const {
    static const struct {
      uint32_t ours, hid;
    } MAP[] = {
        {BTN_A, NATIVE3DS_A},         {BTN_B, NATIVE3DS_B},         {BTN_X, NATIVE3DS_X},
        {BTN_Y, NATIVE3DS_Y},         {BTN_UP, NATIVE3DS_UP},       {BTN_DOWN, NATIVE3DS_DOWN},
        {BTN_LEFT, NATIVE3DS_LEFT},   {BTN_RIGHT, NATIVE3DS_RIGHT}, {BTN_L, NATIVE3DS_L},
        {BTN_R, NATIVE3DS_R},         {BTN_START, NATIVE3DS_START}, {BTN_SELECT, NATIVE3DS_SELECT},
        {BTN_ZL, NATIVE3DS_ZL},       {BTN_ZR, NATIVE3DS_ZR},
    };
    uint32_t hid = 0;
    for (const auto& m : MAP)
      if (buttons & m.ours) hid |= m.hid;
    return hid;
  }

  // The frame's sound to the device; none while fast-forwarding (too much of it, too soon), and never more than a
  // quarter second queued (a slow stretch would leave the sound lagging behind the picture).
  void sound() {
    int16_t pcm[2 * 2048];
    uint32_t got;
    const bool play = audio && speed == 100;
    const Uint32 most = audio ? Uint32(b().audio_rate() / 4) * 4 : 0;
    while ((got = b().audio(console, pcm, 2048)) > 0) {
      if (!play || SDL_GetQueuedAudioSize(audio) > most) continue;
      if (volume < 1.f)
        for (uint32_t i = 0; i < got * 2; i++) pcm[i] = int16_t(pcm[i] * volume);
      SDL_QueueAudio(audio, pcm, got * 4);
    }
    if (audio && !play && SDL_GetQueuedAudioSize(audio)) SDL_ClearQueuedAudio(audio);
  }

  // The console's pace times SPEED percent (0: as fast as it goes), made up after a slow frame, started over after a
  // long one.
  void pace() {
    const auto now = std::chrono::steady_clock::now();
    if (now - fpsSince >= std::chrono::seconds(1)) {
      fps = double(frameCount - fpsFrames) / std::chrono::duration<double>(now - fpsSince).count();
      fpsFrames = frameCount;
      fpsSince = now;
    }
    if (speed <= 0) {
      next = now;
      return;
    }
    next += FRAME_TIME * 100 / speed;
    if (now > next + CATCH_UP) next = now;
    else if (next > now) std::this_thread::sleep_until(next);
  }

  NativeOptions options;
  native3ds_console* console = nullptr;
  SDL_AudioDeviceID audio = 0;
  uint64_t programId = 0, frameCount = 0, fpsFrames = 0;
  bool onGpu = false, touching = false;
  uint32_t buttons = 0;
  float stickX = 0, stickY = 0, volume = 1.f;
  int touchX = 0, touchY = 0, speed = 100;
  double fps = 0;
  std::chrono::steady_clock::time_point next, fpsSince;
  std::vector<uint32_t> pixels[2];
  int sizes[2][2]{};
};

}  // namespace

std::unique_ptr<Core> create_native_core(const NativeOptions& options) { return std::make_unique<NativeCore>(options); }

}  // namespace n3ds
