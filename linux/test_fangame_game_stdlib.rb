# The Android fan-game player puts a game's own rbconfig folder on the load path
# (fangame/src/main/assets/patches/game_stdlib.rb), so Reborn's `gem 'rubygems'` finds rbconfig: the Linux folder
# first, the Windows one when that's all the game ships, nothing when it ships neither, and last on the path.
#   ruby test_fangame_game_stdlib.rb <path to game_stdlib.rb>
require 'tmpdir'
require 'fileutils'

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

patch = File.expand_path(ARGV.fetch(0))
Dir.mktmpdir do |root|
  game = File.join(root, 'Reborn')
  win = File.join(game, 'stdlib', 'x64-mingw32')
  FileUtils.mkdir_p(win)
  File.write(File.join(win, 'rbconfig.rb'), "# rbconfig\n")
  File.write(File.join(win, 'ropeaway_stdlib_probe.rb'), "ROPEAWAY_STDLIB_PROBE = :windows\n")
  first = $LOAD_PATH.first
  Dir.chdir(game) { load patch }
  check('Windows folder added', $LOAD_PATH.last, win)
  check('added last', $LOAD_PATH.first, first)
  require 'ropeaway_stdlib_probe'
  check('a file only there loads', ROPEAWAY_STDLIB_PROBE, :windows)

  linux = File.join(game, 'stdlib', 'x86_64-linux')
  FileUtils.mkdir_p(linux)
  File.write(File.join(linux, 'rbconfig.rb'), "# rbconfig\n")
  check('Linux folder first', RopeawayGameStdlib.rbconfig_dir(game), linux)
  check('none', RopeawayGameStdlib.rbconfig_dir(root), nil)
  size = $LOAD_PATH.size
  Dir.chdir(game) { load patch }
  Dir.chdir(game) { load patch }
  check('added once', $LOAD_PATH.size, size + 1)
end

if $fails.zero?
  puts 'game stdlib: OK'
else
  exit 1
end
