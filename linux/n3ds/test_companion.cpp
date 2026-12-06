// GPL-3.0. The 3DS companion (n3ds_companion.h) on a made-up X cart and game memory: it reads, names the party from the
// cart, draws PARTY and BAG into an SDL software renderer, and closes on B. PD_N3DS_COMPANION_SHOTS=<dir> keeps the
// pictures (party.png, bag.png) to look at.
#include "n3ds_companion.h"
#include "tests/gen6_fixture.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

extern "C" {
#include "pd_png.h"
}

using namespace n3ds;
using namespace gen6_fixture;
namespace fs = std::filesystem;

static size_t lit(SDL_Surface* s) {
  size_t n = 0;
  const auto* px = static_cast<const uint32_t*>(s->pixels);
  for (int i = 0; i < s->w * s->h; i++) n += (px[i] & 0xFFFFFF) != 0;
  return n;
}
static void keep(SDL_Surface* s, const char* name) {
  const char* dir = std::getenv("PD_N3DS_COMPANION_SHOTS");
  if (!dir || !*dir) return;
  std::vector<uint32_t> px(static_cast<const uint32_t*>(s->pixels), static_cast<const uint32_t*>(s->pixels) + s->w * s->h);
  for (auto& p : px) p |= 0xFF000000u;
  const std::string path = std::string(dir) + "/" + name;
  if (!pd_png_write(path.c_str(), s->w, s->h, px.data())) std::fprintf(stderr, "can't write %s\n", path.c_str());
}

int main() {
  const uint64_t X = 0x0004000000055D00ull;
  const fs::path dir = fs::temp_directory_path() / "pd-n3ds-companion-test";
  fs::remove_all(dir);
  fs::create_directories(dir);

  // The cart: X / Y's English text, personal and move records (made-up names, as the manual's pictures use).
  std::vector<std::vector<uint8_t>> textFiles(100);
  textFiles[80] = text({u"Egg", u"Plip", u"Grumbo", u"Fennix"});
  textFiles[13] = text({u"-", u"Bonk", u"Zap", u"Splash Kick"});
  textFiles[96] = text({u"None", u"Tonic", u"Capture Ball", u"Bike Key"});
  textFiles[72] = text({u"Nowhere", u"Mossy Town"});
  auto personal = [](int t1, int t2) {
    std::vector<uint8_t> p(8, 0);
    p[6] = uint8_t(t1), p[7] = uint8_t(t2);
    return p;
  };
  auto move = [](int type, int category, int power) {
    std::vector<uint8_t> m(36, 0);
    m[0] = uint8_t(type), m[2] = uint8_t(category), m[3] = uint8_t(power);
    return m;
  };
  std::vector<uint8_t> zones(0x38 * 3, 0);
  zones[0x38 * 2 + 0x1C] = 1;
  const std::map<std::string, std::vector<uint8_t>> romfs = {
      {"a/0/7/4", garc(textFiles)},
      {"a/2/1/8", garc({personal(0, 0), personal(11, 3), personal(10, 10), personal(9, 17)})},
      {"a/2/1/2", garc({move(0, 0, 0), move(0, 1, 40), move(12, 2, 90), move(10, 1, 60)})},
      {"a/0/1/2", garc({{9}, zones})},
      // The party icons: X / Y's archive, the first species' at 1, 2 and 4 (Gen6IconTable).
      {"a/0/9/3", garc({icon(0x7FFF), icon(0x03E0), icon(0x7C00), {}, icon(0x001F)})},
  };
  const fs::path cartPath = dir / "x.3ds";
  {
    const auto img = cart(romfs);
    std::ofstream(cartPath, std::ios::binary).write(reinterpret_cast<const char*>(img.data()), std::streamsize(img.size()));
  }

  // The game's memory: three in the party, a trainer, two pockets, zone 2.
  const Gen6Config& x = *gen6_config(X);
  std::map<uint32_t, std::vector<uint8_t>> ram;
  std::vector<uint8_t> party(size_t(x.partyStride) * 6, 0);
  for (int slot = 0; slot < 3; slot++) {
    const auto raw = mon(0x1000u + uint32_t(slot) * 0x2345u, 1 + slot, 12 + 7 * slot, 30 - 9 * slot);
    std::memcpy(&party[size_t(slot) * x.partyStride], raw.data(), PK6_STORED);
    std::memcpy(&party[size_t(slot) * x.partyStride + x.partyStatsAt], raw.data() + PK6_STORED, PK6_PARTY - PK6_STORED);
  }
  ram[x.party] = party;
  std::vector<uint8_t> my(0x170, 0);
  my[x.languageAt] = 2;
  const char16_t trainer[] = u"Robin";
  for (int i = 0; i < 5; i++) put16(my, x.nameAt + 2 * i, trainer[i]);
  ram[x.myStatus] = my;
  std::vector<uint8_t> bag(0xE68 + 64 * 4, 0);
  put16(bag, 0x400, 1), put16(bag, 0x402, 12), put16(bag, 0x404, 2), put16(bag, 0x406, 3);
  put16(bag, 0xA40, 3), put16(bag, 0xA42, 1);
  ram[x.bag] = bag;
  ram[x.zone] = {2, 0};
  auto read = [&](uint32_t addr, void* out, uint32_t size) {
    for (const auto& [base, bytes] : ram)
      if (addr >= base && addr + size <= base + bytes.size()) {
        std::memcpy(out, &bytes[addr - base], size);
        return true;
      }
    return false;
  };

  assert(!create_companion(0x00040000000BA800ull, cartPath, dir.string()));  // Gates to Infinity: no companion
  auto companion = create_companion(X, cartPath, dir.string());
  assert(companion);
  SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, 1280, 720, 32, SDL_PIXELFORMAT_RGB888);
  SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(surface);
  assert(surface && renderer);
  companion->open(read);
  companion->draw(renderer, 1280, 720);
  SDL_RenderPresent(renderer);
  assert(lit(surface) > 1280 * 720 / 4);
  keep(surface, "party.png");
  // A: the first one's summary (its stats, moves and types from the cart), then B back to the list.
  assert(!companion->control(1u << 0));
  companion->draw(renderer, 1280, 720);
  SDL_RenderPresent(renderer);
  keep(surface, "summary.png");
  assert(!companion->control(1u << 1));
  // R: the next tab, BAG.
  assert(!companion->control(1u << 9));
  companion->draw(renderer, 1280, 720);
  SDL_RenderPresent(renderer);
  assert(lit(surface) > 1280 * 720 / 4);
  keep(surface, "bag.png");
  // B on a list closes it.
  bool closed = false;
  for (int i = 0; i < 4 && !closed; i++) closed = companion->control(1u << 1);
  assert(closed);
  companion.reset();
  SDL_DestroyRenderer(renderer);
  SDL_FreeSurface(surface);
  fs::remove_all(dir);
  std::puts("n3ds companion: ok");
  return 0;
}
