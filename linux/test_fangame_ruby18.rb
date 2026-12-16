# The Android fan-game player's Ruby 1.8 preload (fangame/src/main/assets/patches/ruby18.rb), run by ctest when a
# ruby is found: script sections written for Ruby 1.8, the forms the old Essentials games (v15 to v18) use that Ruby 3
# refuses, must compile once the preload has mended them, run as 1.8 ran them, and leave a one-line call in
# $RGSS_SCRIPTS. A section that can't be mended is left as it was. A game that loads its scripts from a folder goes
# through the same mending.
# Usage: ruby test_fangame_ruby18.rb ruby18.rb
require 'zlib'

# The Android player is Ruby 3.1, whose parser is parse.y: a newer Ruby that parses with Prism words its complaints
# differently, so this runs under parse.y when it can.
if RUBY_DESCRIPTION.include?('+PRISM') && !ENV['PD_RUBY18_REEXEC']
  ENV['PD_RUBY18_REEXEC'] = '1'
  exec(RbConfig.ruby, '--parser=parse.y', __FILE__, *ARGV)
end

$fails = 0
def check(what, ok)
  puts "#{ok ? 'ok  ' : 'FAIL'} #{what}"
  $fails += 1 unless ok
end

sections = {
  'when colon' => "def r18_when(x)\n  case x\n  when 0: :zero\n  when 1 : :one\n  else :other\n  end\nend\n$r18_when = [r18_when(0), r18_when(1), r18_when(2)]\n",
  'regexp bytes' => "$r18_re = (\"a\\u0085b\" =~ /[\\x7f-\\x9f]/)\n",
  'space paren' => "def r18_two(a, b); a + b; end\n$r18_paren = r18_two (1, 2)\n",
  'next in method' => "def r18_next(x)\n  next if x\n  :ran\nend\n$r18_next = [r18_next(true), r18_next(false)]\n",
  'break in method' => "def r18_break\n  break\n  :after\nend\n$r18_break = r18_break\n",
  'retry in loop' => "$r18_retry = 0\nloop do\n  $r18_retry += 1\n  retry if $r18_retry < 3\n  break\nend\n",
  'read bytes' => "require 'stringio'\n$r18_byte = StringIO.new(\"\\x07abc\".b).read(1)[0]\n",
  'proc return' => "$r18_proc = []\nr18_h = proc { |sender, e|\n  return if e == 1\n  [1].each { |i| return if e == 2 }\n  $r18_proc << e\n}\n[1, 2, 3].each { |e| r18_h.call(nil, e) }\n$r18_proc << proc { |a| next a }.call(4)\n",
  'string input' => "class StringInput\n  def initialize(s); @string = s; @pos = 0; end\n  def getc\n    ch = @string[@pos]\n    @pos += 1\n    ch\n  end\nend\n$r18_getc = StringInput.new(\"\\x05\".b).getc\n",
  'broken' => "def r18_broken(\n",
  'loader' => "def r18_load(code, f)\n  Dir.foreach('.') { }\n  eval(code, nil, f)\nend\nr18_load(\"case 1\\nwhen 1: $r18_loaded = :yes\\nend\\n\", 'Folder.rb')\n"
}
$RGSS_SCRIPTS = sections.map.with_index { |(name, src), i| [i, name, Zlib::Deflate.deflate(src), src.dup] }

# The player's Input (its keys by Windows key code), its frame count, and the app's Win32API stand-in (0 for all).
module Graphics
  @f = 0
  def self.frame_count; @f; end
  def self.tick; @f += 1; end
end
module Input
  @down = []
  @updates = 0
  class << self; attr_accessor :down, :updates; end
  def self.update; @updates += 1; end
  def self.pressex?(vk); @down.include?(vk); end
  # The player's text entry: the phone's keyboard shown while it is on, and what was typed on it since the last read.
  @typed, @typing = +'', false
  class << self; attr_accessor :typed; attr_reader :typing; end
  def self.text_input=(on); @typing = on; end
  def self.gets; t = @typed; @typed = +''; t; end
end
class Win32API
  def initialize(_dll, func, *_rest); @func = func.to_s; end
  def call(*_a); 0; end
  alias Call call
end
# The player's Graphics, at RPG Maker XP's 640x480.
module Graphics
  @w, @h, @resizes = 640, 480, []
  class << self
    attr_reader :resizes
    def width; @w; end
    def height; @h; end
    def resize_screen(w, h); @w, @h = w, h; @resizes << [w, h]; end
    def snap_to_bitmap; nil; end
  end
end
load ARGV[0]

key = Win32API.new('user32', 'GetAsyncKeyState', 'i', 'i')
Input.down = [0x43]
Input.update
check("a game on the player's Input: GetAsyncKeyState answers from its keys", key.call(0x43) & 0x8000 != 0)
check("a game on the player's Input: its update runs once a frame, as before", Input.updates == 1)
# The game's own Input, which asks Windows for each key, and its own key test on top of that (Insurgence).
def Input.update; end
def Input.pressex?(vk); Win32API.new('user32', 'GetAsyncKeyState', 'i', 'i').call(vk) & 0x8000 != 0; end
Graphics.tick; Graphics.tick
check("the game's own pressex? reads the key", Input.pressex?(0x43))
check('a key down reads as down', key.Call(0x43) & 0x8000 != 0 && key.call(0x0D) == 0)
key.call(0x43)
check("the game's own Input: the player's update runs here, once a frame", Input.updates == 2)
Graphics.tick
Input.down = []
check('a key let go reads as up', key.call(0x43) == 0 && Input.updates == 3)
Input.down = [0x25]
kbs = "\0" * 256
Win32API.new('user32', 'GetKeyboardState', 'p', 'i').call(kbs)
check('GetKeyboardState marks the keys down', kbs.getbyte(0x25) == 0x80 && kbs.getbyte(0x43) == 0)
check('other calls keep the stand-in', Win32API.new('user32', 'GetCursorPos', 'p', 'i').call('') == 0)
# The game's own key table by button (Awakening: X is E, Y is F, Z is T; Empire: R is S or Page Down, Y unused).
module Input
  A, B, C, X, Y, Z, L, R = 11, 12, 13, 14, 15, 16, 17, 18
  def self.buttonToKey(button)
    case button
    when A then [0x5A, 0x10]
    when B then [0x58, 0x1B]
    when C then [0x43, 0x0D, 0x20]
    when X then [0x45]
    when Z then [0x54]
    when L then [0x51, 0x21]
    when R then [0x53, 0x22]
    else []
    end
  end
end
Graphics.tick
key.call(0x25)
check("a button the game names other keys for takes the controller's key", Input.buttonToKey(Input::X) == [0x45, 0x41] &&
      Input.buttonToKey(Input::Z) == [0x54, 0x44] && Input.buttonToKey(Input::R) == [0x53, 0x22, 0x57])
check("a key another button has isn't added (S is the game's R)", Input.buttonToKey(Input::Y) == [])
check('a button that has its key keeps its list', Input.buttonToKey(Input::A) == [0x5A, 0x10] &&
      Input.buttonToKey(Input::L) == [0x51, 0x21])
Graphics.tick
key.call(0x25)
check('its keys are added once', Input.buttonToKey(Input::X) == [0x45, 0x41])

broken = sections.keys.index('broken')
$RGSS_SCRIPTS.each_with_index do |s, i|
  next if i == broken
  check("#{s[1]}: left a call to the compiled section", s[3] == "RopeawayRuby18.run(#{i})")
end
check('broken: left as it was', $RGSS_SCRIPTS[broken][3] == sections['broken'])
$RGSS_SCRIPTS.each_with_index { |s, i| RopeawayRuby18.run(i) unless i == broken }

check('when x: reads as when x then', $r18_when == %i[zero one other])
check('a byte escape in a regexp matches the same code point', $r18_re == 1)
check('f (a, b) is a call', $r18_paren == 3)
check('next outside a block returns', $r18_next == [nil, :ran])
check('break outside a loop returns', $r18_break.nil?)
check('retry in a loop goes round again', $r18_retry == 3)
check('read(n)[i] is a byte', $r18_byte == 7)
check('StringInput#getc is a byte', $r18_getc == 5)
check('return in a proc leaves the proc, as 1.8 (a lambda)', $r18_proc == [3, 4])
check('a script loaded from a folder is mended', $r18_loaded == :yes)

check('a proc without a return is left alone', RopeawayRuby18.proc_returns("p = proc { |a| a }\n") == "p = proc { |a| a }\n")
class String; alias getbyte []; alias bytesize size; end
check('String#getbyte stays a byte when a game aliases it to []', "\x07".b.getbyte(0) == 7 && "\u00e9".bytesize == 2)
check('Array#nitems', [1, nil, 2].nitems == 2)
check('Hash#index', { a: 1 }.index(1) == :a)
check('Object#type', 5.type == Integer)
check('Object#id', nil.id == nil.object_id)
check('map without a block reads by index', '42'.split('').map[0] == '4')
check('Thread.critical', (Thread.critical = true) && Thread.critical == true)
Thread.critical = false
check('File.exists?', File.exists?(__FILE__))
check('a line Ruby 3 reads already is left alone', RopeawayRuby18.compile("x = 1 ? 2 : 3\n", 'Plain') && RopeawayRuby18::LOG.none? { |l| l.start_with?('Plain') })

require 'tmpdir'
Dir.mktmpdir do |tmp|
  game = File.join(tmp, 'game')
  saves = File.join(tmp, 'saves') + '/'
  Dir.mkdir(game)
  Dir.mkdir(saves)
  File.binwrite(File.join(game, 'Game.rxdata'), 'old save')
  File.binwrite(File.join(game, 'Game_1.rxdata'), 'second')
  File.binwrite(File.join(saves, 'Game_1.rxdata'), 'kept')
  Object.const_set(:RopeawaySaves, Module.new { const_set(:DIR, saves) })
  Object.const_set(:RTP, Module.new { def self.getSaveFolder; '.'; end })
  Dir.chdir(game) do
    RopeawayRuby18.save_folder
    check('a writable game folder keeps its saves', RTP.getSaveFolder == '.')
    RopeawayRuby18.define_singleton_method(:writable?) { |_| false }
    RopeawayRuby18.save_folder
  end
  check('a read-only game folder saves in the app', RTP.getSaveFolder == saves)
  check('its save is copied over, the original kept', File.binread(File.join(saves, 'Game.rxdata')) == 'old save' &&
    File.exist?(File.join(game, 'Game.rxdata')))
  check('a save already in the app is never overwritten', File.binread(File.join(saves, 'Game_1.rxdata')) == 'kept')
  # Opalo's LastSave.dat: written by its bare name beside the game, read back the same way.
  File.binwrite(File.join(game, 'LastSave.dat'), "1\nfalse")
  File.binwrite(File.join(game, 'Note.txt'), 'game note')
  Dir.chdir(game) do
    check("a loose file is read from the game's folder until there's a copy", File.open('LastSave.dat', 'rb', &:read) == "1\nfalse")
    File.open('LastSave.dat', 'w') { |f| f.write("3\ntrue") }
    check('writing a loose file goes to the saves', File.binread(File.join(saves, 'LastSave.dat')).delete("\r") == "3\ntrue" &&
      File.binread(File.join(game, 'LastSave.dat')) == "1\nfalse")
    check('reading it back takes the copy', File.open('LastSave.dat', 'rb', &:read).delete("\r") == "3\ntrue")
    check('a loose file never written is read in place', File.read('Note.txt') == 'game note')
    check('a path with a folder is left alone', !RopeawayRuby18::LooseFiles.path('Data/x.dat', 'wb', {}).start_with?(saves))
    check('an open for writing by flags goes to the saves',
      RopeawayRuby18::LooseFiles.path('x.dat', File::WRONLY | File::CREAT, {}) == File.join(saves, 'x.dat'))
  end
  check('another folder is left alone', RopeawayRuby18::LooseFiles.path('x.dat', 'w', {}) == 'x.dat')
  RopeawayRuby18::LooseFiles.dir = nil
  ENV.delete('TEMP'); ENV.delete('TMP'); ENV.delete('TMPDIR')
  RopeawayRuby18.temp_folder
  check('a TEMP folder there is', ENV['TEMP'] == saves)
end

class StringInput
  def initialize(s); @s = s.b; @pos = 0; end
  def getc; return nil if @pos >= @s.bytesize; c = @s[@pos]; @pos += 1; c; end
  def read(n); r = @s.byteslice(@pos, n); @pos += n; r; end
end
class Interpreter
  def setup(list, id); @list = list; end
  def script; @list.map { |c| c.parameters[0] }; end
end
Command = Struct.new(:code, :parameters)
class Game_System
  attr_accessor :hm7
end
# Essentials' tilemap, its tileset too tall to show (the player refuses it) unless each tile is copied out.
class CustomTilemap
  attr_reader :diffsizes, :shown
  def initialize; @diffsizes = false; @shown = []; end
  def getRegularTile(_sprite, id)
    raise 'Operation not supported for mega surfaces' unless @diffsizes
    @shown << id
  end
end
# Essentials' typed name entry (Bushido's), which reads each key from Windows; the C button typed its letter.
module Input
  LEFT, RIGHT, BACKSPACE, ENTER, ESC = 4, 6, 24, 19, 20
  @held = []
  class << self; attr_accessor :held; end
  def self.repeat?(b); @held.include?(b); end
end
class Window_TextEntry_Keyboard
  attr_accessor :active
  attr_reader :text
  def initialize; @text = +''; @active = true; @disposed = false; end
  def insert(ch); @text << ch; end
  def refresh; end
  def disposed?; @disposed; end
  def dispose; @disposed = true; end
  def update
    return @text.chop! if Input.repeat?(Input::BACKSPACE)
    insert('c') if Input.repeat?(:C)
  end
end
# Bushido copies its fonts into Windows' font folder before the load screen, saying so where it can't.
module FontInstaller
  @asked = 0
  class << self; attr_reader :asked; end
  def self.install; @asked += 1; end
end
Dir.mktmpdir do |tmp|
  File.binwrite(File.join(tmp, 'Game.ini'), "[Game]\r\nLibrary=RGSS104E.dll\r\nTitle=Pokemon Bushido\r\n")
  Dir.chdir(tmp) do
    check("the game's title is read from its Game.ini", RopeawayRuby18.game_title == 'Pokemon Bushido')
    RopeawayRuby18.late_shims
  end
end
check('no Game.ini, no title', RopeawayRuby18.game_title == '')
check("Bushido's and Awakening's name entries take the phone's keyboard, other games' don't",
      RopeawayRuby18.phone_name_entry?('Pokemon Bushido') && RopeawayRuby18.phone_name_entry?('Pokemon Awakening') &&
      !RopeawayRuby18.phone_name_entry?('Pokemon Opalo') && !RopeawayRuby18.phone_name_entry?(''))
entry = Window_TextEntry_Keyboard.new
Input.typed = +'before'
entry.update
check("a name entry opens the phone's keyboard, dropping what was typed before", Input.typing == true && entry.text == '')
Input.typed = +'Ke'
entry.update
check('what is typed on it goes in', entry.text == 'Ke')
Input.typed = +"n\tji"
Input.held = [:C]
entry.update
check("the game's letter keys type nothing twice", entry.text == 'Kenji')
Input.held = [Input::BACKSPACE]
entry.update
check('its delete key reaches the game', entry.text == 'Kenj')
Input.held = [:C]
entry.active = false
entry.update
check('an entry not in use is left to the game', entry.text == 'Kenjc')
Input.held = []
entry.dispose
check('closing it closes the keyboard', Input.typing == false && entry.disposed?)
FontInstaller.install
check("Bushido's font install is skipped", FontInstaller.asked.zero?)
gs = Game_System.new
gs.hm7 = true
check('a Mode 7 map is drawn flat', gs.hm7 == false)
tm = CustomTilemap.new
tm.getRegularTile(nil, 400)
check('a tileset too tall to show is drawn tile by tile', tm.diffsizes && tm.shown == [400])
it = Interpreter.new
it.setup([Command.new(355, [+'enable_random ()']), Command.new(655, [+'return () if x']), Command.new(101, [+'Hi ()'])], 1)
check("an event's f () reads as f()", it.script == ['enable_random()', 'return () if x', 'Hi ()'])
check('Marshal.load reads a StringInput', Marshal.load(StringInput.new(Marshal.dump([1, 'ab']))) == [1, 'ab'])
check('MiniRegistry answers with the default', MiniRegistry.get(MiniRegistry::HKEY_CURRENT_USER, 'x', 'y', 0) == 0)

# Older Essentials' Sprite_Resizer: Graphics answers its own 512x384, the player's resize kept as oldresizescreen, and
# an empty pbSetResizeFactor (GS Vitro) that never calls it.
$ResizeFactor, $ResizeOffsetX, $ResizeOffsetY = 1.0, 0, 0
RopeawayRuby18.fit_screen
check('a game without Sprite_Resizer keeps the player as it is', Graphics.resizes.empty?)
module Graphics
  class << self
    alias_method :oldresizescreen, :resize_screen
    def width; 512; end
    def height; 384; end
  end
end
RopeawayRuby18.fit_screen
check("the player takes the game's own size", Graphics.resizes == [[512, 384]] &&
  RopeawayRuby18::REAL_SIZE.map(&:call) == [512, 384])
RopeawayRuby18.fit_screen
check('a player already at that size is left alone', Graphics.resizes == [[512, 384]])

# Bushido's Main (999_Main.rb) stops on a graphics chip whose largest picture is under 16384 (the emulator's, many
# phones'): the check is left out, the rest of the file runs, and its line numbers stay.
def mkxp?; true; end
Object.const_set(:Bitmap, Class.new { def self.max_size; 8192; end }) unless Object.const_defined?(:Bitmap)
main = "if mkxp? && Bitmap.max_size < 0x4000\r\n" \
       "  raise(\"\\nWeakHardwareError:\\nYour GPU is too old to run the MKXP version of this game.\\n\\nMax Texture size: \#{Bitmap.max_size}\")\r\n" \
       "end\r\n\r\n$r18_main = __LINE__\r\n"
check("Bushido's GPU size check is left out, its lines kept", RopeawayRuby18.without_gpu_check(main).lines.size == main.lines.size &&
  !RopeawayRuby18.without_gpu_check(main).include?('WeakHardwareError'))
ran = (RopeawayRuby18.eval_file(main, '999_Main.rb'); true) rescue false
check('its Main runs on to the end', ran && $r18_main == 5)
other = "raise 'WeakHardwareError' if false\n"
check('other code naming it is left alone', RopeawayRuby18.without_gpu_check(other) == other)

exit($fails.zero? ? 0 : 1)
