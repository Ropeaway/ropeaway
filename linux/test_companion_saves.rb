# SAVES IN THE GAME'S FOLDER (pc_companion.rb), run by ctest when a ruby is found: System.data_directory and an older
# game's RTP.getSaveFolder answer the game's folder, the saves in the old place are copied over once (and stay
# there), and a game folder that already has a save is never written over.
# Usage: ruby test_companion_saves.rb pc_companion.rb
require 'tmpdir'
require 'fileutils'
root = Dir.mktmpdir('pd_saves')
game = File.join(root, 'Pokemon Game')
appdata = File.join(root, 'AppData', 'Pokemon Game')
FileUtils.mkdir_p(game)
FileUtils.mkdir_p(appdata)
File.open(File.join(appdata, 'Game.rxdata'), 'wb') { |f| f.write("old save \x00\x01") }
File.open(File.join(appdata, 'Game_2.rxdata'), 'wb') { |f| f.write('second') }
ENV['POKEDAISY_PC_SAVE_DIR'] = game.gsub('/', '\\')
$appdata = appdata
module System
  def self.data_directory; $appdata + '/'; end
end
module Graphics
  def self.update; end
end
eval(File.read(ARGV[0]).sub(/\nPokeDaisyCompanion\.\w+.*\z/m, "\n"), TOPLEVEL_BINDING) rescue (puts "load: #{$!}")
ok = true
check = lambda do |name, got, want|
  good = got == want
  puts "#{name}: #{got.inspect}#{good ? '' : " (wanted #{want.inspect})"}"
  ok &&= good
end
norm = lambda { |p| p.to_s.gsub('\\', '/') }

# v19 and later
check.call('data_directory is the game folder', norm.call(System.data_directory), game + '/')
check.call('the save came over', File.open(File.join(game, 'Game.rxdata'), 'rb') { |f| f.read }, "old save \x00\x01")
check.call('every save came over', File.file?(File.join(game, 'Game_2.rxdata')), true)
check.call('the old save stays', File.file?(File.join(appdata, 'Game.rxdata')), true)
check.call('no temp left', Dir.entries(game).grep(/tmp/).empty?, true)

# A save made in the game's folder since is never written over by the old place's.
File.open(File.join(game, 'Game.rxdata'), 'wb') { |f| f.write('newer') }
PokeDaisySaves.instance_variable_set(:@carried, {})
System.data_directory
check.call('the newer save stays', File.open(File.join(game, 'Game.rxdata'), 'rb') { |f| f.read }, 'newer')

# Older Essentials: RTP defined by the game's scripts after the companion.
saved = File.join(root, 'Saved Games', 'Old Game')
FileUtils.mkdir_p(saved)
File.open(File.join(saved, 'Game.rxdata'), 'wb') { |f| f.write('xp save') }
FileUtils.rm_f(Dir[File.join(game, '*.rxdata')])
PokeDaisySaves.instance_variable_set(:@carried, {})
$saved = saved
module RTP
  def self.getSaveFolder; $saved; end
  def self.getSaveFileName(n); getSaveFolder.gsub(/[\/\\]$/, '') + '/' + n; end
end
check.call('getSaveFileName is in the game folder', norm.call(RTP.getSaveFileName('Game.rxdata')), game + '/Game.rxdata')
check.call('the XP save came over', File.open(File.join(game, 'Game.rxdata'), 'rb') { |f| f.read }, 'xp save')

FileUtils.rm_rf(root)
puts ok ? 'ok' : 'FAILED'
exit(ok ? 0 : 1)
