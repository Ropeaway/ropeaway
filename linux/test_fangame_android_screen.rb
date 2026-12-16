# The Android fan-game player keeps a game full screen (fangame/src/main/assets/patches/android_screen.rb): what
# Essentials' screen size option does at start (Graphics.fullscreen = false, Graphics.scale, Graphics.center) and a
# window resize do nothing, while Graphics.resize_screen still sets the game's own picture size and then has the
# player fit its picture box to that size (WIDE VIEW, a zoom step).
#   ruby test_fangame_android_screen.rb <path to android_screen.rb>

# A stand-in for mkxp-z's Graphics module on Android that notes every call. Its picture box is mkxp-z's
# (GraphicsPrivate::recalculateScreenSize): the game's shape, as big as fits in the window, centred. As on Android,
# resize_screen sets the game's size but not the box (the window, the game's surface, never changes for it); setting
# fixed_aspect_ratio fits the box again, and so does the surface changing size (SDL's resize, checkResize).
module Graphics
  @calls = []
  @res = [640, 480]
  @win = [2400, 1080]
  @fixed = true
  class << self
    attr_reader :calls, :box
    def fullscreen; @full = true if @full.nil?; @full; end
    def fullscreen=(on); @calls << [:fullscreen=, on]; @full = on; end
    def scale=(k); @calls << [:scale=, k]; end
    def center; @calls << [:center]; end
    def resize_window(w, h, recenter = false); @calls << [:resize_window, w, h, recenter]; end
    def resize_screen(w, h); @calls << [:resize_screen, w, h]; @res = [w, h]; end
    def width; @res[0]; end
    def height; @res[1]; end
    def fixed_aspect_ratio; @fixed; end
    def fixed_aspect_ratio=(on); @calls << [:fixed_aspect_ratio=, on]; @fixed = on; fit; end
    def surface(w, h); @win = [w, h]; fit; end
    def fit
      ww, wh = @win
      unless @fixed
        @box = [0, 0, ww, wh]
        return
      end
      sw, sh = ww, wh
      res = @res[0].to_f / @res[1]
      win = ww.to_f / wh
      if res > win
        sh = (sw / res).to_i
      elsif res < win
        sw = (sh * res).to_i
      end
      @box = [(ww - sw) / 2, (wh - sh) / 2, sw, sh]
    end
  end
  fit
end

load ARGV.fetch(0)

$fails = 0
def check(what, got, want)
  if got == want
    puts "android screen #{what}: #{got.inspect}"
    return
  end
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

# Essentials v19 to v21's pbSetResizeFactor with the default screen size (1).
Graphics.resize_screen(512, 384)
Graphics.fullscreen = false if Graphics.fullscreen
Graphics.scale = 1.0
Graphics.center
Graphics.resize_window(1024, 768)
check('only resize_screen (and its fit) reaches the player', Graphics.calls,
      [[:resize_screen, 512, 384], [:fixed_aspect_ratio=, true]])
check('still full screen', Graphics.fullscreen, true)

# A 2400 x 1080 phone, the game on the whole screen: 4:3 between black bars, 1440 x 1080 in the middle.
check('own size', Graphics.box, [480, 0, 1440, 1080])
# WIDE VIEW (the companion's 856 x 384, the screen's shape): the picture fills the screen's width, not the 4:3 box.
Graphics.resize_screen(856, 384)
check('wide view fills the screen', Graphics.box, [0, 2, 2400, 1076])
# A menu at the game's own size: the 4:3 box again.
Graphics.resize_screen(512, 384)
check('a menu at its own size', Graphics.box, [480, 0, 1440, 1080])
# Zoom 80% (640 x 480) keeps the shape; zoom 133% with WIDE VIEW (640 x 288) fills the screen again.
Graphics.resize_screen(640, 480)
check('zoom 80%', Graphics.box, [480, 0, 1440, 1080])
Graphics.resize_screen(640, 288)
check('zoom 133% wide', Graphics.box, [0, 0, 2400, 1080])
# Between the wings (the views make the game's surface 1600 x 1080): SDL's resize fits it, then WIDE VIEW in that
# room (568 x 384) fills it.
Graphics.surface(1600, 1080)
Graphics.resize_screen(568, 384)
check('wide between the wings', Graphics.box, [1, 0, 1597, 1080])

# Older Essentials (Sprite_Resizer) keeps the player's resize under another name and puts its own in its place: the
# fit still follows, through the name it kept.
class << Graphics
  alias_method :oldresizescreen, :resize_screen
  def resize_screen(w, h)
    oldresizescreen(w, h)
  end
end
Graphics.surface(2400, 1080)
Graphics.resize_screen(856, 384)
check('through the game\'s own resize', Graphics.box, [0, 2, 2400, 1076])

# A game that turned the fixed shape off keeps it off (the picture stretched over the window, as it asked).
Graphics.fixed_aspect_ratio = false
Graphics.resize_screen(512, 384)
check('fixed shape kept off', [Graphics.fixed_aspect_ratio, Graphics.box], [false, [0, 0, 2400, 1080]])

if $fails.zero?
  puts 'android screen: OK'
else
  exit 1
end
