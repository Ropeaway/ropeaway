# AUTOSAVE in PC fan games (pc_companion.rb, PokeDaisyAutosave), run by ctest when a ruby is found: the rules are
# autosave_check's (which moments keep one, settled on the map, the gaps, the game's own save clearing what waits),
# the autosave is written by the game's own save code to <save>.autosave and never to the save itself (Essentials v19
# and later: SaveData.save_to_file; older: pbSave with the file's name swapped), a save code that also touches another
# file is stopped before it does, and the summaries are autosave_info_write's format.
# Usage: ruby test_companion_autosave.rb pc_companion.rb
require 'tmpdir'
require 'fileutils'
root = Dir.mktmpdir('pd_autosave')
ENV['POKEDAISY_PC_AUTOSAVE'] = '1'
ENV['POKEDAISY_PC_LOG'] = File.join(root, 'companion.log')
module Graphics
  def self.update; end
  def self.frame_count; 0; end
  def self.frame_rate; 40; end
end
eval(File.read(ARGV[0]).sub(/\nPokeDaisyCompanion\.\w+.*\z/m, "\n"), TOPLEVEL_BINDING) rescue (puts "load: #{$!}")
ok = true
check = lambda do |name, got, want|
  good = got == want
  puts "#{name}: #{got.inspect}#{good ? '' : " (wanted #{want.inspect})"}"
  ok &&= good
end
A = PokeDaisyAutosave
W = A::Watch

# ---- the rules (test_autosave.c's moments) ----
field = { :valid => true, :field => true, :battle => false, :trainer => false, :party_alive => true, :badges => 2,
          :caught => 10, :mapsec => 'ROUTE 4', :place => 'ROUTE 4', :newest => 'GLIMMOTH', :champion => false,
          :saves => 0 }
run = lambda do |w, s, from, to|
  t = from
  found = nil
  while t <= to
    k, arg = w.check(s.merge(:now => t))
    if k != A::NONE
      w.kept(t)
      found = [k, arg, t]
      break
    end
    t += 250
  end
  found
end
w = W.new
check.call('nothing happens: none kept', run.call(w, field, 1000, 300000), nil)
s = field.merge(:badges => 3, :field => false)
check.call('a badge waits for the map', run.call(w, s, 300250, 310000), nil)
got = run.call(w, s.merge(:field => true), 310250, 320000)
check.call('a badge, once settled', got && got[0], A::BADGE)
check.call('settled 1.5 s first', got && got[2] >= 310250 + A::SETTLE_MS, true)
badgeAt = got[2]
s = s.merge(:field => true)
b = s.merge(:battle => true, :trainer => true, :field => false)
run.call(w, b, 320250, 330000)
got = run.call(w, s, 330250, 360000)
check.call('a trainer beaten', got && got[0], A::TRAINER)
check.call('30 s after the last', got && got[2] >= badgeAt + A::GAP_MS, true)
run.call(w, b.merge(:trainer => false), 400000, 401000)
check.call('a wild battle keeps none', run.call(w, s, 401250, 440000), nil)
run.call(w, b, 440250, 441000)
check.call('a lost battle keeps none', run.call(w, s.merge(:party_alive => false), 441250, 480000), nil)
s = s.merge(:caught => 11)
got = run.call(w, s, 480250, 520000)
check.call('a new Pokemon, named', got && got[0, 2], [A::CAUGHT, 'GLIMMOTH'])
caughtAt = got[2]
s = s.merge(:mapsec => 'MOSSDEW TOWN', :place => 'MOSSDEW TOWN')
got = run.call(w, s, caughtAt + 250, caughtAt + 200000)
check.call('a new area', got && got[0, 2], [A::AREA, 'MOSSDEW TOWN'])
check.call('two minutes apart', got && got[2] >= caughtAt + A::AREA_GAP_MS, true)
at = got[2]
s = s.merge(:mapsec => 'ROUTE 9', :place => 'ROUTE 9', :badges => 4)
got = run.call(w, s, at + 250, at + 100000)
check.call('a badge names it over the area', got && got[0], A::BADGE)
at = got[2]
s = s.merge(:caught => 12, :field => false)
run.call(w, s, at + 250, at + 2000)
s = s.merge(:saves => 1, :field => true)
check.call("the game's own save clears what waits", run.call(w, s, at + 2250, at + 100000), nil)
s = s.merge(:champion => true)
got = run.call(w, s, at + 100250, at + 200000)
check.call('the Hall of Fame', got && got[0], A::CHAMPION)
got = run.call(w, s, got[2] + 250, got[2] + 700000)
check.call('ten minutes of play', got && got[0], A::PLAYED)

# ---- a mock game ----
game = File.join(root, 'Pokemon Game')
FileUtils.mkdir_p(game)
real = File.join(game, 'Game.rxdata')
File.open(real, 'wb') { |f| Marshal.dump({ :real => true }, f) }
realBytes = File.open(real, 'rb') { |f| f.read }
$clock = 1000.0
class << PokeDaisyCompanion
  def now; $clock; end
end
class Mon
  attr_accessor :name, :level, :hp, :species
  def initialize(n, l); @name = n; @level = l; @hp = 10; @species = n.to_sym; end
  def egg?; false; end
end
class Player
  attr_accessor :name, :party, :badge_count
  def initialize; @name = 'Rowan'; @party = [Mon.new('Glimmoth', 12), Mon.new('Pebblit', 9)]; @badge_count = 1; end
end
$player = Player.new
class Scene_Map
  def update; end
end
class GameMap
  attr_accessor :map_id
  def name; { 1 => 'Mossdew Town', 2 => 'Route 4' }[@map_id]; end
end
class Interp
  attr_accessor :run
  def running?; @run; end
end
class GameSystem
  attr_accessor :map_interpreter, :save_count
end
class GamePlayer
  def moving?; false; end
end
class GameTemp
  attr_accessor :message_window_showing
end
$game_map = GameMap.new
$game_map.map_id = 1
$game_system = GameSystem.new
$game_system.map_interpreter = Interp.new
$game_system.save_count = 4
$game_player = GamePlayer.new
$game_temp = GameTemp.new
$scene = Scene_Map.new
module SaveData
  def self.save_to_file(path)
    File.open(path, 'wb') { |f| Marshal.dump({ :player => $player.name, :map => $game_map.map_id }, f) }
  end
end
SaveData.const_set(:FILE_PATH, real)
play = lambda do |seconds|
  (seconds * 2).to_i.times do
    $clock += 0.5
    $scene.update
    A.tick
  end
end
auto = real + '.autosave'
info = lambda { |path| File.file?(path) ? Hash[File.read(path).lines.map { |l| l.chomp.split('=', 2) }] : {} }
play.call(3)
saved = info.call(real + '.saved.ini')
check.call('the save as loaded is described', saved['savetime'], File.mtime(real).to_i.to_s)
check.call('... with its party', [saved['party'], saved['mon0'], saved['trainer'], saved['place']],
           ['2', "GLIMMOTH\tLV 12", 'ROWAN', 'MOSSDEW TOWN'])
$player.badge_count = 2
$game_system.map_interpreter.run = true # the gym leader's event still running
play.call(40)
check.call('none while an event runs', File.file?(auto), false)
$game_system.map_interpreter.run = false
play.call(3)
check.call('v19+: kept by SaveData.save_to_file', File.file?(auto) && File.open(auto, 'rb') { |f| Marshal.load(f) },
           { :player => 'Rowan', :map => 1 })
a = info.call(auto + '.ini')
check.call('its summary', [a['kind'], a['badges'], a['savetime'], a['declined'], a['hours'], a['toplevel']],
           ['BADGE', '2', File.mtime(real).to_i.to_s, '0', '0', '12'])
check.call('the save is untouched', File.open(real, 'rb') { |f| f.read }, realBytes)
check.call('no temporary file left', Dir.entries(game).grep(/tmp/), [])
check.call('counted for the toast', A.count, 1)

# The game saves: its summary is written again, and what waited is in the save.
$player.party << Mon.new('Sprigly', 5)
File.open(real, 'wb') { |f| Marshal.dump({ :real => 2 }, f) }
File.utime(Time.now + 60, Time.now + 60, real)
play.call(1)
saved = info.call(real + '.saved.ini')
check.call("the game's save described", [saved['savetime'], saved['party']], [File.mtime(real).to_i.to_s, '3'])

# A new area: kept after two minutes.
$game_map.map_id = 2
play.call(130)
a = info.call(auto + '.ini')
check.call('a new area kept', [a['kind'], a['arg'], a['place']], ['AREA', 'ROUTE 4', 'ROUTE 4'])

# ---- older Essentials: pbSave with the file name swapped ----
Object.send(:remove_const, :SaveData)
module RTP
  def self.getSaveFileName(n); File.join($game, n); end
end
$game = game
def pbSave(safesave = false)
  File.open(RTP.getSaveFileName('Game.rxdata'), 'wb') do |f|
    Marshal.dump($player.name, f)
    $game_system.save_count += 1
    Marshal.dump($game_system.save_count, f)
  end
  true
rescue
  false
end
PokeDaisyCompanion.instance_variable_set(:@saveFileAt, nil)
realBytes = File.open(real, 'rb') { |f| f.read }
File.delete(auto)
$player.badge_count = 3
play.call(40)
check.call('older: kept by pbSave', File.file?(auto) && File.open(auto, 'rb') { |f| [Marshal.load(f), Marshal.load(f)] },
           ['Rowan', 5])
check.call('older: the save is untouched', File.open(real, 'rb') { |f| f.read }, realBytes)
check.call('older: the save count put back', $game_system.save_count, 4)
check.call('older: getSaveFileName answers as before', RTP.getSaveFileName('Game.rxdata'), real)

# A save code that also renames the save (a backup rotation): stopped before it does, AUTOSAVE off for the play.
def pbSave(safesave = false)
  File.rename(RTP.getSaveFileName('Game_2.rxdata'), RTP.getSaveFileName('Game_3.rxdata'))
  File.open(RTP.getSaveFileName('Game.rxdata'), 'wb') { |f| Marshal.dump(1, f) }
  true
rescue
  false
end
other = File.join(game, 'Game_2.rxdata')
File.open(other, 'wb') { |f| f.write('slot two') }
before = File.open(auto, 'rb') { |f| f.read }
$player.badge_count = 4
play.call(40)
check.call('the rotation is stopped', [File.file?(other), File.file?(File.join(game, 'Game_3.rxdata'))], [true, false])
check.call('the save is still untouched', File.open(real, 'rb') { |f| f.read }, realBytes)
check.call('the last autosave stays', File.open(auto, 'rb') { |f| f.read }, before)
check.call('AUTOSAVE off for the play', A.instance_variable_get(:@off), true)
check.call('the log says why', File.read(ENV['POKEDAISY_PC_LOG']).include?('off for this game'), true)
check.call('files open as before after', File.open(other, 'rb') { |f| f.read }, 'slot two')

FileUtils.rm_rf(root)
puts ok ? 'ok' : 'FAILED'
exit(ok ? 0 : 1)
