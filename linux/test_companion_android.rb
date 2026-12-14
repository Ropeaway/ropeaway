# The companion as the Android app's mkxp-z player runs it (fangame/.../CompanionFiles.java), run by ctest when a ruby
# is found: POKEDAISY_PC_OUT, _BOOK and _LOG set, POKEDAISY_PC_INPUT=native, and no asks file, pad file, restart or
# save folder. In a mock Essentials v20 game it must write the party, the place and the battle (with the player's
# moves for the app's battle card) and the book, keep them up to date, and leave the rest alone: the controller isn't
# fed, the screen is never resized (no ZOOM or WIDE VIEW without the desktop's asks), and the saves preload's
# System.data_directory still answers.
# Usage: ruby test_companion_android.rb pc_companion.rb
require 'json'
require 'tmpdir'

dir = Dir.mktmpdir('pd_android')
OUTF = File.join(dir, 'state.json')
BOOKF = File.join(dir, 'book.json')
ENV['POKEDAISY_PC_OUT'] = OUTF
ENV['POKEDAISY_PC_BOOK'] = BOOKF
ENV['POKEDAISY_PC_LOG'] = File.join(dir, 'companion.log')
ENV['POKEDAISY_PC_INPUT'] = 'native'
ENV['POKEDAISY_PC_LEAN'] = '0'
%w[POKEDAISY_PC_CMD POKEDAISY_PC_PAD POKEDAISY_PC_RESTART POKEDAISY_PC_EXE POKEDAISY_PC_SAVE_DIR].each { |k| ENV.delete(k) }

# The Android saves preload runs first (MainActivity.writeSaveDirScript).
module System
  def self.data_directory; '/storage/game/'; end
end
$resized = []
module Graphics
  @frame_count = 0
  class << self
    attr_accessor :frame_count
    def frame_rate; 40; end
    def width; 512; end
    def height; 384; end
    def update; @frame_count += 1; end
    def resize_screen(w, h); $resized << [w, h]; end
  end
end
module Input
  C = 13; B = 12; A = 11; DOWN = 2; UP = 8; LEFT = 4; RIGHT = 6
  def self.update; end
  def self.press?(b); false; end
  def self.trigger?(b); false; end
end
def pbGetMapNameFromId(id); id == 3 ? 'Route 1' : ''; end

module GameData
  class Species
    Row = Struct.new(:species, :form, :name, :types)
    DATA = [Row.new(:SPARKIT, 0, 'Sparkit', [:ELECTRIC]), Row.new(:LEAFA, 0, 'Leafa', [:GRASS, :POISON])]
    def self.get(id); DATA.find { |s| s.species == id }; end
    def self.each_species; DATA.each { |s| yield s }; end
    def self.each; DATA.each { |s| yield s }; end
  end
  class Item
    def self.get(id); Struct.new(:name, :description).new(id.to_s.capitalize, ''); end
  end
end
Mon = Struct.new(:species, :name, :level, :hp, :totalhp, :status, :types, :form, :item)
Move = Struct.new(:id, :name, :type, :power, :pp, :total_pp, :status) do
  def statusMove?; status; end
  def physicalMove?(t = nil); false; end
end
Battler = Struct.new(:species, :level, :hp, :totalhp, :status, :types, :form, :moves) do
  def fainted?; hp <= 0; end
  def pokemon; nil; end
end
Battle = Struct.new(:battlers)
Dex = Struct.new(:seen_count, :owned_count) do
  def seen?(s); true; end
  def owned?(s); s == :SPARKIT; end
end
Player = Struct.new(:name, :party, :money, :badge_count, :pokedex)
$player = Player.new('Daisy', [Mon.new(:SPARKIT, 'Zap', 12, 30, 34, nil, [:ELECTRIC], 0, nil)], 500, 1, Dex.new(2, 1))
$bag = Struct.new(:pockets).new([[], [[:POTION, 3]]])
module PokemonBag
  def self.pocket_names; %w[Items]; end
end
$game_map = Struct.new(:map_id).new(3)
$game_temp = Struct.new(:in_battle).new(false)

load ARGV[0]
C = PokeDaisyCompanion
ok = true
check = lambda do |name, got, want|
  good = got == want
  puts "android #{name}: #{got.inspect}#{good ? '' : " (wanted #{want.inspect})"}"
  ok &&= good
end
run = lambda do
  C.instance_variable_set(:@last, 0.0)
  10.times { Graphics.update }
  JSON.parse(File.read(OUTF)) rescue {}
end

s = run.call
check.call('state written', File.file?(OUTF), true)
check.call('party', (s['party'] || []).map { |m| [m['species'], m['name'], m['level'], m['hp'], m['maxhp']] },
           [['Sparkit', 'Zap', 12, 30, 34]])
check.call('place', [s['map_id'], s['map']], [3, 'Route 1'])
check.call('not in battle', s['battle'], false)
check.call('book written', (JSON.parse(File.read(BOOKF))['dex'] || []).map { |d| [d['n'], d['s']] },
           [['Sparkit', 2], ['Leafa', 1]])

# A change shows at the next write.
$player.party[0].hp = 12
s = run.call
check.call('hp updated', s['party'][0]['hp'], 12)

# A wild battle: the foe, and the player's battler with its moves.
moves = [Move.new(:THUNDERSHOCK, 'Zap Shot', :ELECTRIC, 40, 30, 30, false),
         Move.new(:GROWL, 'Growl', :NORMAL, 0, 40, 40, true), nil]
battle = Battle.new([Battler.new(:SPARKIT, 12, 12, 34, nil, [:ELECTRIC], 0, moves),
                     Battler.new(:LEAFA, 5, 18, 20, nil, [:GRASS, :POISON], 0, [])])
C.instance_variable_set(:@battle, battle)
$game_temp.in_battle = true
s = run.call
check.call('in battle', s['battle'], true)
check.call('foe', (s['foes'] || []).map { |f| [f['species'], f['level'], f['types']] }, [['Leafa', 5, %w[GRASS POISON]]])
mine = s['mine'] || {}
check.call('mine', [mine['species'], mine['hp'], mine['types']], ['Sparkit', 12, ['ELECTRIC']])
check.call('moves', (mine['moves'] || []).map { |m| [m['name'], m['type'], m['power'], m['cat'], m['pp'], m['maxpp']] },
           [['Zap Shot', 'ELECTRIC', 40, 'SPECIAL', 30, 30], ['Growl', 'NORMAL', 0, 'STATUS', 40, 40]])

# What only the desktop does stays off.
check.call('no resize', $resized, [])
check.call('pad not fed', C.instance_variable_get(:@feedOn) ? true : false, false)
check.call('saves preload answers', System.data_directory, '/storage/game/')
check.call('no temp left', Dir.entries(dir).grep(/tmp/), [])
fails = C.instance_variable_get(:@failures)
puts "android failures: #{fails.inspect}" unless fails.empty?
exit(ok ? 0 : 1)
