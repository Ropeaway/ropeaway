// GPL-3.0. See n3ds_companion.h. The DS shell hosts a Gen 6 or 7 game as DsGame::Kalos: the cart's names, types, moves and
// Gen 6's chart in a DsOrigin (ds_set_kalos), the party and bag in a DsCompanion.
#include "n3ds_companion.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "companion.h"
#include "companion_ui.h"
#include "map_art.h"
#include "retro_pad.h"

extern "C" {
#include "pd_canvas.h"
#include "pd_tables.h"
#include "pd_ui.h"
extern int pd_ds_ui_size, pd_ds_ui_size_docked, pd_ds_theme;
extern bool pd_ds_dark;
}

// dsperate/frontend.cpp: the DS wings' party panel, which the 3DS wings draw the same way.
pd_snapshot ds_party_snapshot(const DsCompanion&);
bool ds_party_icon(pd_canvas*, const DsMon&, const std::vector<std::vector<uint32_t>>&, int x, int y, bool faded);

namespace n3ds {
namespace {

const char* game_title(uint64_t id) {
  switch (id) {
    case 0x0004000000055D00ull: return "Pokémon X";
    case 0x0004000000055E00ull: return "Pokémon Y";
    case 0x000400000E4C3100ull: return "X Legacy";
    case 0x000400000E4C3200ull: return "Y Legacy";
    case 0x000400000011C400ull: return "Pokémon Omega Ruby";
    case 0x000400000011C500ull: return "Pokémon Alpha Sapphire";
    case 0x000400000FF5C400ull: return "Rising Ruby";
    case 0x000400000FF5C500ull: return "Sinking Sapphire";
    case 0x0004000000164800ull: return "Pokémon Sun";
    case 0x0004000000175E00ull: return "Pokémon Moon";
    case 0x00040000001B5000ull: return "Pokémon Ultra Sun";
    case 0x000400000FF5B100ull: return "Prismatic Moon";
    case 0x00040000001B5100ull: return "Pokémon Ultra Moon";
    default: return nullptr;
  }
}

// The cart's tables as the DS companion takes them: its type numbers (Fairy in slot 9) and its chart in quarters.
DsOrigin as_origin(const Gen6Tables& t, int lastSpecies) {
  DsOrigin o;
  o.species = t.species, o.moves = t.moves, o.items = t.items;
  o.lastSpecies = lastSpecies;
  o.speciesTypes.reserve(t.speciesTypes.size());
  for (const auto& p : t.speciesTypes) o.speciesTypes.push_back({uint8_t(gen6_to_ds_type(p[0])), uint8_t(gen6_to_ds_type(p[1]))});
  o.moveMeta.reserve(t.moveMeta.size());
  for (const auto& m : t.moveMeta) o.moveMeta.push_back({uint8_t(gen6_to_ds_type(m[0])), m[1]});
  int gen6Of[18];
  for (int g = 0; g < 18; g++) gen6Of[gen6_to_ds_type(g)] = g;
  for (int a = 0; a < 18; a++)
    for (int d = 0; d < 18; d++) o.chart[size_t(a * 18 + d)] = uint8_t(gen6_type_percent(gen6Of[a], gen6Of[d]) / 25);
  return o;
}

DsCompanion as_snapshot(const Gen6Sample& s, const Gen6Tables& t) {
  DsCompanion c;
  c.game = DsGame::Kalos;
  c.valid = s.valid;
  c.trainer = s.trainer;
  c.map = s.zone;
  for (const auto& m : s.party) {
    DsMon d;
    d.species = m.species, d.level = m.level, d.hp = m.hp, d.maxHp = m.maxHp, d.heldItem = m.heldItem;
    d.personality = m.pid, d.experience = m.exp, d.status = m.status, d.egg = m.egg;
    d.gender = m.genderless ? 0 : m.female ? 2 : 1;
    d.nature = m.nature, d.friendship = m.friendship;
    d.stats = m.stats, d.ivs = m.ivs, d.evs = m.evs, d.moves = m.moves, d.pp = m.pp;
    d.nickname = !m.nickname.empty() ? m.nickname
                 : size_t(m.species) < t.species.size() ? t.species[size_t(m.species)] : std::string("?");
    c.party.push_back(std::move(d));
  }
  for (const auto& i : s.bag) c.bag.push_back({i.id, i.count, i.pocket});
  return c;
}

class Gen6Companion final : public Companion {
 public:
  Gen6Companion(uint64_t id, const std::filesystem::path& cart, const std::string& dataDir)
      : config_(*gen6_config(id)), layout_(*gen6_layout(id)), cart_(cart), title_(game_title(id)) {
    shell_ = std::make_unique<DsCompanionUi>();
    shell_->init(dataDir);
    shell_->hostSettings = true;  // SETTINGS: this game's facts
    previousTypes_ = pd_ds_types;
    // The party icons, from the cart once (they don't change with the language).
    if (!load_icons(cart_, layout_, icons_)) std::fprintf(stderr, "3DS companion: can't read the cart's icons\n");
  }
  ~Gen6Companion() override {
    ds_set_kalos(nullptr);
    pd_ds_types = previousTypes_;
    if (ui_) SDL_DestroyTexture(ui_);
    for (SDL_Texture* t : wingTex_)
      if (t) SDL_DestroyTexture(t);
  }

  void open(const ReadMemory& read) override {
    sample(read);
    std::fprintf(stderr, "3DS companion: %s, %zu in the party, %zu items, zone %d\n", snap_.valid ? "read" : "no read",
                 snap_.party.size(), snap_.bag.size(), zone_);
  }
  void refresh(const ReadMemory& read) override { sample(read); }
  Facts facts(const ReadMemory& read) override {
    sample(read);
    Facts f;
    if (!snap_.valid) return f;
    f.valid = true, f.zone = zone_, f.trainer = snap_.trainer, f.place = place_ == "-" ? std::string() : place_;
    for (const DsMon& m : snap_.party) {
      f.species.push_back(m.egg ? 0 : m.species);
      if (!m.egg) f.topLevel = std::max(f.topLevel, m.level);
      f.party.push_back(m.egg ? std::string("EGG") : std::string(ds_species(m.species, DsGame::Kalos)) + "\tLV " + std::to_string(m.level));
    }
    return f;
  }

  void drawWing(SDL_Renderer* r, const SDL_Rect& box, int which, int oh) override {
    if (which < 0 || which > 1 || box.w < 64 || box.h < 64) return;
    // As the DS wings: one scale for both (from the wing's width and the window's height), 150 canvas pixels across at
    // least so the party's names fit.
    const int scale = std::max(1, std::min(box.w / 150, oh / 300));
    const int w = std::min(WING_W, box.w / scale), h = std::min(WING_H, box.h / scale);
    SDL_Texture*& tex = wingTex_[which];
    if (!tex) tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, WING_W, WING_H);
    if (!tex) return;
    if (wingPixels_.size() < size_t(WING_W) * WING_H) wingPixels_.resize(size_t(WING_W) * WING_H);
    pd_canvas c;
    pd_canvas_init(&c, w, h, wingPixels_.data());
    pd_fill(&c, 0, 0, w, h, 0x000000);
    if (which == 0) {
      const pd_snapshot hs = ds_party_snapshot(snap_);
      struct Ctx {
        const DsCompanion* s;
        const std::vector<std::vector<uint32_t>>* art;
      } ctx{&snap_, &icons_};
      pd_ui_party_panel_icons(&c, nullptr, &hs, [](pd_canvas* c, void* data, int slot, int x, int y, bool fainted) {
        const auto& ctx = *static_cast<Ctx*>(data);
        return ds_party_icon(c, ctx.s->party[size_t(slot)], *ctx.art, x, y, fainted);
      }, &ctx);
    } else {
      std::vector<std::string> rows;
      rows.push_back(std::string("GAME\t") + (title_ ? title_ : "-"));
      if (!snap_.valid) {
        rows.push_back("WAITING\tFor the game's save");
      } else {
        rows.push_back("TRAINER\t" + snap_.trainer);
        rows.push_back("PLACE\t" + place_);
        rows.push_back("PARTY\t" + std::to_string(snap_.party.size()));
        rows.push_back("BAG\t" + std::to_string(snap_.bag.size()) + " ITEMS");
      }
      std::vector<const char*> list;
      for (const auto& row : rows) list.push_back(row.c_str());
      pd_ui_facts_panel(&c, "TRAINER", list.data(), int(list.size()));
    }
    const SDL_Rect src{0, 0, w, h};
    SDL_UpdateTexture(tex, &src, wingPixels_.data(), w * 4);
    const SDL_Rect dst{box.x + (box.w - w * scale) / 2, box.y + (box.h - h * scale) / 2, w * scale, h * scale};
    SDL_RenderCopy(r, tex, &src, &dst);
  }

 private:
  static constexpr int WING_W = 512, WING_H = 1024;
  void sample(const ReadMemory& read) {
    const Gen6Sample s = gen6_read(config_, read);
    // The names come in the save's language: the cart's tables are read again when it's another (or not yet read).
    if (s.valid && (!tables_.ok() || s.language != language_)) {
      language_ = s.language;
      if (load_tables(cart_, layout_, s.language, tables_)) origin_ = as_origin(tables_, layout_.maxSpecies);
      else std::fprintf(stderr, "3DS companion: can't read the cart's names\n");
    }
    ds_set_kalos(tables_.ok() ? &origin_ : nullptr, title_, layout_.eggIcon());
    types_ = {"Fairy", origin_.chart.data()};
    pd_ds_types = tables_.ok() ? &types_ : previousTypes_;
    shell_->set_game(DsGame::Kalos);
    snap_ = tables_.ok() ? as_snapshot(s, tables_) : DsCompanion{};
    place_ = s.zone >= 0 && size_t(s.zone) < tables_.zonePlaces.size() && tables_.zonePlaces[size_t(s.zone)] < tables_.places.size()
                 ? tables_.places[tables_.zonePlaces[size_t(s.zone)]] : std::string("-");
    zone_ = s.zone;
  }

 public:

  bool control(uint32_t pressed) override {
    // The 3DS buttons to the shell's (libretro's joypad numbers).
    static const std::pair<uint32_t, int> MAP[] = {
        {1u << 0, RETRO_DEVICE_ID_JOYPAD_A}, {1u << 1, RETRO_DEVICE_ID_JOYPAD_B}, {1u << 2, RETRO_DEVICE_ID_JOYPAD_X},
        {1u << 3, RETRO_DEVICE_ID_JOYPAD_Y}, {1u << 4, RETRO_DEVICE_ID_JOYPAD_UP}, {1u << 5, RETRO_DEVICE_ID_JOYPAD_DOWN},
        {1u << 6, RETRO_DEVICE_ID_JOYPAD_LEFT}, {1u << 7, RETRO_DEVICE_ID_JOYPAD_RIGHT}, {1u << 8, RETRO_DEVICE_ID_JOYPAD_L},
        {1u << 9, RETRO_DEVICE_ID_JOYPAD_R}, {1u << 10, RETRO_DEVICE_ID_JOYPAD_START}, {1u << 11, RETRO_DEVICE_ID_JOYPAD_SELECT},
    };
    unsigned retro = 0;
    for (const auto& [bit, id] : MAP)
      if (pressed & bit) retro |= 1u << id;
    return retro && shell_->control(retro) && (!shell_->frame.moreOpened || !pd_ui_back(&shell_->frame));
  }

  void draw(SDL_Renderer* r, int ow, int oh) override {
    // UI SIZE: the canvas (341 x 256 and up) at the DS companion's scale for this window.
    static const int leastW[3] = {560, 427, 320}, leastH[3] = {420, 320, 240};
    const int u = pd_ds_ui_size >= 0 && pd_ds_ui_size < 3 ? pd_ds_ui_size : 1;
    const int sc = std::max(1, std::min(std::min(ow / 341, oh / 256), std::min(ow / leastW[u], oh / leastH[u])));
    const int cw = std::clamp(ow / sc, 341, 1024), ch = std::clamp(oh / sc, 256, 768);
    if (!ui_ || cw != w_ || ch != h_) {
      if (ui_) SDL_DestroyTexture(ui_);
      ui_ = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, cw, ch);
      w_ = cw, h_ = ch;
      pixels_.assign(size_t(cw) * ch, 0);
    }
    if (!ui_) return;
    pd_canvas canvas;
    pd_canvas_init(&canvas, w_, h_, pixels_.data());
    shell_->settings.theme = pd_ds_theme;
    shell_->darkMode = pd_ds_dark;
    const pd_option_row rows[] = {{"GAME", title_ ? title_ : "-"}, {"TRAINER", snap_.valid ? snap_.trainer.c_str() : "-"},
                                  {"PLACE", place_.c_str()}};
    shell_->hostRows = rows, shell_->hostRowCount = 3, shell_->hostInfo = 3, shell_->hostSelected = 0;
    shell_->draw(&canvas, snap_, tables_.ok(), map_, icons_);
    shell_->hostRows = nullptr;
    SDL_UpdateTexture(ui_, nullptr, pixels_.data(), w_ * 4);
    const SDL_Rect dst{(ow - w_ * sc) / 2, (oh - h_ * sc) / 2, w_ * sc, h_ * sc};
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    SDL_RenderCopy(r, ui_, nullptr, &dst);
  }

 private:
  const Gen6Config& config_;
  const Gen6Layout& layout_;
  std::filesystem::path cart_;
  const char* title_;
  std::unique_ptr<DsCompanionUi> shell_;
  Gen6Tables tables_;
  int language_ = -1;
  DsOrigin origin_;
  struct pd_ds_types types_{};
  const struct pd_ds_types* previousTypes_ = nullptr;
  DsCompanion snap_;
  std::string place_ = "-";
  DsMapArt map_;
  std::vector<std::vector<uint32_t>> icons_;
  SDL_Texture* ui_ = nullptr;
  SDL_Texture* wingTex_[2] = {nullptr, nullptr};
  std::vector<uint32_t> wingPixels_;
  int zone_ = -1;
  int w_ = 0, h_ = 0;
  std::vector<uint32_t> pixels_;
};

}  // namespace

std::unique_ptr<Companion> create_companion(uint64_t titleId, const std::filesystem::path& cart, const std::string& dataDir) {
  if (!gen6_config(titleId)) return nullptr;
  return std::make_unique<Gen6Companion>(titleId, cart, dataDir);
}

}  // namespace n3ds
