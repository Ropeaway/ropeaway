# ZOOM and WIDE VIEW as the Android app's mkxp-z player asks for them (fangame/.../FanZoom.java), run by ctest when a
# ruby is found: the companion's environment as CompanionFiles.prepare sets it, with POKEDAISY_PC_CMD pointing at the
# asks file the player writes. The file's text is made from FanZoom.java's own format string, so a change there that
# the companion can't read fails here. In a mock game on the map: LT zooms out once the map is quiet, a message and a
# battle get the game's own size back, WIDE VIEW takes the phone screen's shape (more map, not a stretch), RT with WIDE
# VIEW zooms in in that shape, and the state file says what the player shows (zoom_pct, wide_shown, the game's own
# size for its layout). Turning both off gives the game its own size back. With the player's screen patch
# (android_screen.rb, loaded before the companion as on Android), the player's picture box follows each resize: WIDE
# VIEW fills the screen's width instead of the 4:3 box the game started in.
# Usage: ruby test_companion_android_zoom.rb pc_companion.rb FanZoom.java [android_screen.rb]
require 'json'
require 'tmpdir'

dir = Dir.mktmpdir('pd_android_zoom')
OUTF = File.join(dir, 'state.json')
ASKS = File.join(dir, 'asks.txt')
ENV['POKEDAISY_PC_OUT'] = OUTF
ENV['POKEDAISY_PC_BOOK'] = File.join(dir, 'book.json')
ENV['POKEDAISY_PC_LOG'] = File.join(dir, 'companion.log')
ENV['POKEDAISY_PC_INPUT'] = 'native'
ENV['POKEDAISY_PC_LEAN'] = '0'
ENV['POKEDAISY_PC_CMD'] = ASKS
%w[POKEDAISY_PC_PAD POKEDAISY_PC_RESTART POKEDAISY_PC_EXE POKEDAISY_PC_SAVE_DIR].each { |k| ENV.delete(k) }

# FanZoom.asks: String.format(Locale.ROOT, "<format>", zoom, wide ? 1 : 0, w, h). Java's %d is Ruby's.
java = File.open(ARGV[1], 'rb') { |f| f.read }
FORMAT = java[/String\.format\(Locale\.ROOT,\s*"([^"]*)"/, 1]
abort 'FanZoom.java: no asks format found' unless FORMAT
FORMAT_TEXT = FORMAT.gsub('\\n', "\n")
$stamp = Time.now - 100
def asks(zoom, wide, w = 2400, h = 1080)
  File.open(ASKS + '.tmp', 'wb') { |f| f.write(format(FORMAT_TEXT, zoom, wide ? 1 : 0, wide ? w : 0, wide ? h : 0)) }
  File.rename(ASKS + '.tmp', ASKS)
  $stamp += 1 # a new modification time each write, whatever the file system's clock steps are
  File.utime($stamp, $stamp, ASKS)
end
asks(0, false)

module System
  def self.data_directory; '/storage/game/'; end
end
module Graphics
  @frame_count = 0
  @w = 512
  @h = 384
  @resizes = []
  @win = [2400, 1080]
  class << self
    attr_accessor :frame_count
    attr_reader :resizes, :box
    def frame_rate; 40; end
    def width; @w; end
    def height; @h; end
    def update; @frame_count += 1; end
    # As on Android: the game's size changes, the picture box (mkxp-z's, the game's shape in the surface) doesn't.
    def resize_screen(w, h); @w = w; @h = h; @resizes << [w, h]; end
    def fixed_aspect_ratio; true; end
    def fixed_aspect_ratio=(_on); fit; end
    def surface(w, h); @win = [w, h]; fit; end
    def fit
      ww, wh = @win
      k = [ww.to_f / @w, wh.to_f / @h].min
      @box = [(@w * k).to_i, (@h * k).to_i]
    end
  end
  fit
end
module Input
  C = 13; B = 12; A = 11; DOWN = 2; UP = 8; LEFT = 4; RIGHT = 6
  def self.update; end
  def self.press?(b); false; end
  def self.trigger?(b); false; end
end
class Scene_Map; end
class MockInterp; attr_accessor :running; def running?; @running; end; end
class MockSystem; def map_interpreter; @it ||= MockInterp.new; end; end
class MockTemp; attr_accessor :message_window_showing, :in_battle; end
$scene = Scene_Map.new
$game_system = MockSystem.new
$game_temp = MockTemp.new

SCREEN_PATCH = ARGV[2]
load SCREEN_PATCH if SCREEN_PATCH
load ARGV[0]
C = PokeDaisyCompanion
clock = [100.0]
(class << C; self; end).send(:define_method, :now) { clock[0] }
ok = true
check = lambda do |name, got, want|
  good = got == want
  puts "android zoom #{name}: #{got.inspect}#{good ? '' : " (wanted #{want.inspect})"}"
  ok &&= good
end
# A quarter second of play: ten frames (the companion looks every ten), then the clock moves on.
play = lambda do |seconds|
  (seconds * 4).round.times do
    10.times { Graphics.update }
    clock[0] += 0.25
  end
end
state = lambda do
  C.instance_variable_set(:@last, 0.0)
  10.times { Graphics.update }
  JSON.parse(File.read(OUTF)) rescue {}
end
size = lambda { [Graphics.width, Graphics.height] }

play.call(2)
check.call('the asks file is read', C.instance_variable_get(:@cmdStamp).nil?, false)
check.call('no zoom asked: own size', [size.call, Graphics.resizes.size], [[512, 384], 0])

# L2 (LT on the desktop): one step out, 80%, at the next look at the asks (the map has been quiet for a second).
asks(-1, false)
play.call(0.5)
check.call('zoom out', size.call, [640, 480])
check.call('zoom out, 4:3 box', Graphics.box, [1440, 1080]) if SCREEN_PATCH
s = state.call
check.call('zoom shown', [s['zoom_pct'], s['screen_w'], s['screen_h'], s['wide_shown']], [80, 512, 384, nil])

# A message: the game's own size at once; back a second after it ends.
$game_temp.message_window_showing = true
play.call(0.25)
check.call('message at its own size', size.call, [512, 384])
$game_temp.message_window_showing = false
play.call(2)
check.call('zoom back after the message', size.call, [640, 480])

# A battle: its own size, and back on the map after it.
$game_temp.in_battle = true
play.call(0.25)
check.call('battle at its own size', [size.call, state.call['zoom_pct']], [[512, 384], 100])
$game_temp.in_battle = false
play.call(2)
check.call('zoom back after the battle', size.call, [640, 480])

# WIDE VIEW on a 2400 x 1080 phone, at 100%: the game's height, the screen's shape (856 = 384 * 20 / 9 to 8 pixels).
asks(0, true)
play.call(2)
check.call('wide view', size.call, [856, 384])
check.call('wide view fills the screen', Graphics.box, [2400, 1076]) if SCREEN_PATCH
s = state.call
check.call('wide shown, own size for the layout', [s['wide_shown'], s['screen_w'], s['screen_h'], s['zoom_pct']],
           [1, 512, 384, 100])

# A menu keeps the game's own shape.
$game_temp.message_window_showing = true
play.call(0.25)
check.call('menu in its own shape', [size.call, state.call['wide_shown']], [[512, 384], nil])
check.call('menu in the 4:3 box', Graphics.box, [1440, 1080]) if SCREEN_PATCH
$game_temp.message_window_showing = false
play.call(2)

# R2 with WIDE VIEW: zoomed in (133%) in the screen's shape.
asks(1, true)
play.call(2)
check.call('zoom in, wide', [size.call, state.call['zoom_pct']], [[640, 288], 133])
check.call('zoom in, wide, fills the screen', Graphics.box, [2400, 1080]) if SCREEN_PATCH

# The room changed (another screen shape): WIDE VIEW follows it.
Graphics.surface(2000, 1200)
asks(1, true, 2000, 1200)
play.call(2)
check.call('wide follows the room', size.call, [480, 288])
check.call('wide fills the new room', Graphics.box, [2000, 1200]) if SCREEN_PATCH

# Both off: the game's own size.
asks(0, false)
play.call(2)
check.call('both off', [size.call, state.call['zoom_pct']], [[512, 384], 100])
check.call('never turned off', C.zoomOff ? true : false, false)
check.call('no temp left', Dir.entries(dir).grep(/tmp/), [])
fails = C.instance_variable_get(:@failures)
puts "android zoom failures: #{fails.inspect}" unless fails.empty?
exit(ok ? 0 : 1)
