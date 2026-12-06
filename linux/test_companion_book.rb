# THE BOOK (pc_companion.rb's book.json: BAG, DEX, GUIDE) in a mock game, run by ctest when a ruby is found: an
# Essentials v20 / v21 game ($bag, $player.pokedex, GameData), a v16 to v18 one ($PokemonBag, $Trainer.seen / owned,
# PBSpecies, Data/encounters.dat) and a Reborn style one ($cache). Each runs in a process of its own. 'battle': the
# battle hook in an old game whose scripts define pbStartBattle again after the hook (the foe card came back empty).
# Usage: ruby test_companion_book.rb pc_companion.rb [new|old|reborn|battle]
require 'json'
require 'rbconfig'

unless ARGV[1]
  ok = %w[new old reborn battle].all? do |k|
    system(RbConfig.ruby, __FILE__, ARGV[0], k)
  end
  exit(ok ? 0 : 1)
end

KIND = ARGV[1]
BOOKF = File.join(ENV['TEMP'] || '/tmp', "pd_book_#{KIND}_#{Process.pid}.json")
ENV['POKEDAISY_PC_BOOK'] = BOOKF
module Graphics
  def self.frame_count; 0; end
  def self.frame_rate; 40; end
  def self.update; end
end
module Input
  C = 13; B = 12; A = 11; DOWN = 2; UP = 8; LEFT = 4; RIGHT = 6
  def self.update; end
end
MAPS = { 3 => 'Route 1', 4 => 'Route 1', 8 => 'Dark Cave', 9 => 'Town' }
def pbGetMapNameFromId(id); MAPS[id] || ''; end

case KIND
when 'new'
  module GameData
    class Item
      Row = Struct.new(:name, :description)
      DATA = { :POTION => Row.new('Potion', 'Heals 20 HP.'), :POKEBALL => Row.new('Poke Ball', 'Catches.'),
               :BIKE => Row.new('Bike', 'Rides fast.') }
      def self.get(id); DATA[id]; end
    end
    class Species
      Row = Struct.new(:species, :form, :name, :types)
      DATA = [Row.new(:SPARKIT, 0, 'Sparkit', [:ELECTRIC]), Row.new(:SPARKIT, 1, 'Sparkit', [:ELECTRIC, :FLYING]),
              Row.new(:LEAFA, 0, 'Leafa', [:GRASS, :POISON]), Row.new(:RATTO, 0, 'Ratto', [:NORMAL])]
      def self.each_species; DATA.each { |s| yield s if s.form == 0 }; end
      def self.each; DATA.each { |s| yield s }; end
      def self.get(id); DATA.find { |s| s.species == id && s.form == 0 }; end
    end
    class Encounter
      Row = Struct.new(:map, :version, :types)
      DATA = [Row.new(3, 0, { :Land => [[60, :RATTO, 2, 4], [40, :LEAFA, 3, 5]] }),
              Row.new(4, 0, { :Land => [[100, :RATTO, 5, 6]], :OldRod => [[100, :SPARKIT, 10, 10]] }),
              Row.new(8, 0, { :Cave => [[100, :RATTO, 9, 9]] }), Row.new(8, 1, { :Cave => [[100, :LEAFA, 1, 1]] })]
      def self.each; DATA.each { |e| yield e }; end
    end
  end
  module PokemonBag
    def self.pocket_names; %w[Items Medicine Balls Key]; end
  end
  class Dex
    def owned?(s); s == :SPARKIT; end
    def seen?(s); [:SPARKIT, :LEAFA].include?(s); end
  end
  Bag = Struct.new(:pockets)
  $bag = Bag.new([[], [[:BIKE, 1]], [[:POTION, 3]], [[:POKEBALL, 5]], []])
  Player = Struct.new(:name, :pokedex, :party)
  $player = Player.new('Daisy', Dex.new, [])
  $PokemonGlobal = Struct.new(:encounter_version).new(0)
when 'old'
  module PBSpecies
    NAMES = [nil, 'Sparkit', 'Leafa', 'Ratto']
    def self.maxValue; 3; end
    def self.getName(i); NAMES[i]; end
  end
  module PBItems
    def self.getName(i); [nil, 'Tonic', 'Rope', 'Bike'][i]; end
  end
  module MessageTypes; ItemDescriptions = 7; end
  def pbGetMessage(t, i); t == 7 ? "Text #{i}" : ''; end
  def pbPocketNames; ['', 'Items', 'Medicine', 'Balls', 'Key']; end
  def pbGetSpeciesData(sp, form, what); what == 8 ? [nil, 13, 12, 0][sp] : nil; end
  SpeciesType1 = 8; SpeciesType2 = 9
  class PokemonBag
    def initialize; @pockets = [[], [[2, 1]], [[1, 4]], [], [[3, 1]]]; end
  end
  $PokemonBag = PokemonBag.new
  Trainer = Struct.new(:name, :seen, :owned, :party)
  $Trainer = Trainer.new('Daisy', [false, true, true, false], [false, true, false, false], [])
  ENCDATA = { 3 => [[25, 10, 10], [[[3, 2, 4], [2, 3, 3]], nil, nil, nil, [[1, 10, 12]]]],
              9 => [[25, 0, 0], [nil, nil, [[3, 20, 25]]]] }
  def load_data(f); f == 'Data/encounters.dat' ? ENCDATA : raise('no file'); end
when 'battle'
  module PBSpecies
    def self.getName(i); [nil, 'Sparkit', 'Leafa'][i]; end
  end
  class PokeBattle_Battler
    attr_reader :species, :level, :hp, :totalhp, :form, :status
    def initialize(sp, lv); @species = sp; @level = lv; @hp = 10; @totalhp = 20; @form = 0; @status = 0; end
    def isFainted?; @hp <= 0; end
    def pbTypes(x = false); [13]; end
    def pokemon; nil; end
  end
  class PokeBattle_Battle
    attr_reader :battlers
    def initialize(foe); @battlers = [PokeBattle_Battler.new(1, 5), PokeBattle_Battler.new(foe, 7)]; end
    def pbStartBattle(canlose = false); 'first'; end
    def pbParty(i); []; end
  end
  Game_Temp = Struct.new(:in_battle)
  $game_temp = Game_Temp.new(false) # never set, as in Essentials v15 / v16 games and Reborn
when 'reborn'
  # The shapes read from Reborn, Rejuvenation and Desolation's scripts: $cache.pkmn[sym] wraps the forms (no name or
  # types of its own), $cache.mapdata[id] has a list per kind, dexList keeps a hash per species (Rejuvenation: an
  # entry object with its marks per form), and @contents keeps the quantities.
  ItemRow = Struct.new(:name, :desc)
  MonRow = Struct.new(:name, :Type1, :Type2)
  class MonWrapper
    def initialize(row); @row = row; end
    def [](form); @row; end
  end
  class MapMetadata
    attr_reader :Land, :Cave, :OldRod
    def initialize(land = nil, cave = nil, rod = nil); @Land = land; @Cave = cave; @OldRod = rod; end
  end
  Cache = Struct.new(:items, :pkmn, :mapdata)
  md = Hash.new { MapMetadata.new }
  md[9] = MapMetadata.new({ :LEAFA => [[50, 7, 9], [10, 11, 12]] }, nil, { :SPARKIT => [[100, 5, 5]] })
  md[4] = MapMetadata.new
  $cache = Cache.new({ :TONIC => ItemRow.new('Tonic', 'Heals.') },
                     { :SPARKIT => MonWrapper.new(MonRow.new('Sparkit', :ELECTRIC, nil)),
                       :LEAFA => MonWrapper.new(MonRow.new('Leafa', :GRASS, :POISON)),
                       :RATTO => MonWrapper.new(MonRow.new('Ratto', :NORMAL, nil)) }, md)
  def getItemName(i); $cache.items[i].name; end
  def getMonName(sp, form = 0); $cache.pkmn[sp][form].name; end
  class PokemonBag
    attr_reader :pockets
    def initialize; @pockets = [nil, [:TONIC]]; @contents = { :TONIC => 2 }; end
  end
  $PokemonBag = PokemonBag.new
  class PokedexListEntry
    attr_reader :forms
    def initialize(forms); @forms = forms; end
  end
  Dex = Struct.new(:dexList)
  Trainer = Struct.new(:name, :pokedex, :party)
  $Trainer = Trainer.new('Daisy', Dex.new({ :SPARKIT => { :seen? => true, :owned? => false },
                                            :LEAFA => { :seen? => true, :owned? => true },
                                            :RATTO => PokedexListEntry.new({ 'Normal' => { :seen => true, :owned => 0 },
                                                                              'Alt' => { :seen => true, :owned => 1 } }) }),
                         [])
end

src = File.read(ARGV[0])
eval(src.sub(/\nPokeDaisyCompanion\.\w+.*\z/m, "\n"), TOPLEVEL_BINDING) rescue (puts "load: #{$!}")
C = PokeDaisyCompanion
ok = true
check = lambda do |name, got, want|
  good = got == want
  puts "#{KIND} #{name}: #{got.inspect}#{good ? '' : " (wanted #{want.inspect})"}"
  ok &&= good
end

if KIND == 'battle'
  C.hook_battle
  # A later script of the game's defines the battle again, over the wrapper.
  class PokeBattle_Battle
    def pbStartBattle(canlose = false)
      $seen = [PokeDaisyCompanion.in_battle?, PokeDaisyCompanion.foes.map { |f| [f['species'], f['level']] }]
      'again'
    end
  end
  C.hook_battle
  r = PokeBattle_Battle.new(2).pbStartBattle
  check.call('the newest definition ran', r, 'again')
  check.call('in battle, foe read', $seen, [true, [['Leafa', 7]]])
  check.call('out of battle after', C.in_battle? ? true : false, false)
  C.hook_battle
  check.call('wrapped once only', PokeBattle_Battle.instance_methods.grep(/pokedaisy_battle_pbStart/).size, 2)
  exit(ok ? 0 : 1)
end
C.book_tick(100.0)
book = JSON.parse(File.read(BOOKF)) rescue {}
log = C.instance_variable_get(:@failures)
puts "#{KIND} failures: #{log.inspect}" unless log.empty?
bag = (book['bag'] || []).map { |p| [p['name'], p['items'].map { |i| [i['n'], i['q']] }] }
dex = (book['dex'] || []).map { |d| [d['n'], d['s'], d['t']] }
guide = (book['guide'] || []).map { |a| [a['map'], a['ids'], a['wild'].map { |w| [w['n'], w['lo'], w['hi'], w['k']] }] }
case KIND
when 'new'
  check.call('bag', bag, [['Items', [['Bike', 1]]], ['Medicine', [['Potion', 3]]], ['Balls', [['Poke Ball', 5]]],
                          ['Key', []]])
  check.call('item text', book['bag'][1]['items'][0]['d'], 'Heals 20 HP.')
  check.call('dex', dex, [['Sparkit', 2, ['ELECTRIC']], ['Leafa', 1, %w[GRASS POISON]], ['Ratto', 0, ['NORMAL']]])
  check.call('guide', guide, [['Route 1', [3, 4], [['Ratto', 2, 6, 'GRASS'], ['Leafa', 3, 5, 'GRASS'],
                                                   ['Sparkit', 10, 10, 'FISHING']]],
                              ['Dark Cave', [8], [['Ratto', 9, 9, 'CAVE']]]])
  # A write with nothing changed is left out; a change is written at the next tick, not sooner than BOOK_EVERY.
  File.open(BOOKF, 'wb') { |f| f.write('x') }
  C.book_tick(101.0)
  check.call('not sooner', File.read(BOOKF), 'x')
  C.book_tick(110.0)
  check.call('unchanged not written', File.read(BOOKF), 'x')
  $bag.pockets[2][0][1] = 2
  C.book_tick(120.0)
  check.call('change written', (JSON.parse(File.read(BOOKF))['bag'][1]['items'][0]['q'] rescue nil), 2)
when 'old'
  check.call('bag', bag, [['Items', [['Rope', 1]]], ['Medicine', [['Tonic', 4]]], ['Balls', []], ['Key', [['Bike', 1]]]])
  check.call('item text', book['bag'][1]['items'][0]['d'], 'Text 1')
  check.call('dex marks', dex.map { |d| [d[0], d[1]] }, [['Sparkit', 2], ['Leafa', 1], ['Ratto', 0]])
  check.call('guide', guide, [['Route 1', [3], [['Ratto', 2, 4, 'GRASS'], ['Leafa', 3, 3, 'GRASS'],
                                                ['Sparkit', 10, 12, 'FISHING']]],
                              ['Town', [9], [['Ratto', 20, 25, 'SURF']]]])
when 'reborn'
  check.call('bag', bag, [['POCKET 1', [['Tonic', 2]]]])
  check.call('dex', dex, [['Sparkit', 1, ['ELECTRIC']], ['Leafa', 2, %w[GRASS POISON]], ['Ratto', 2, ['NORMAL']]])
  check.call('guide', guide, [['Town', [9], [['Leafa', 7, 12, 'GRASS'], ['Sparkit', 5, 5, 'FISHING']]]])
end
File.delete(BOOKF) rescue nil
exit(ok ? 0 : 1)
