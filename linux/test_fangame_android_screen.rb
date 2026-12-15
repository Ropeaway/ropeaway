# The Android fan-game player keeps a game full screen (fangame/src/main/assets/patches/android_screen.rb): what
# Essentials' screen size option does at start (Graphics.fullscreen = false, Graphics.scale, Graphics.center) and a
# window resize do nothing, while Graphics.resize_screen still sets the game's own picture size.
#   ruby test_fangame_android_screen.rb <path to android_screen.rb>

# A stand-in for mkxp-z's Graphics module that notes every call.
module Graphics
  @calls = []
  class << self
    attr_reader :calls
    def fullscreen; @full = true if @full.nil?; @full; end
    def fullscreen=(on); @calls << [:fullscreen=, on]; @full = on; end
    def scale=(k); @calls << [:scale=, k]; end
    def center; @calls << [:center]; end
    def resize_window(w, h, recenter = false); @calls << [:resize_window, w, h, recenter]; end
    def resize_screen(w, h); @calls << [:resize_screen, w, h]; end
  end
end

load ARGV.fetch(0)

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

# Essentials v19 to v21's pbSetResizeFactor with the default screen size (1).
Graphics.resize_screen(512, 384)
Graphics.fullscreen = false if Graphics.fullscreen
Graphics.scale = 1.0
Graphics.center
Graphics.resize_window(1024, 768)
check('only resize_screen reaches the player', Graphics.calls, [[:resize_screen, 512, 384]])
check('still full screen', Graphics.fullscreen, true)

if $fails.zero?
  puts 'android screen: OK'
else
  exit 1
end
