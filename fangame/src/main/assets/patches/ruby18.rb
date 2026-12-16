# encoding: utf-8
# Ropeaway: Ruby 1.8 fan games on the Ruby 3.1 player.
# Older Pokemon Essentials games (v15 to v18) were written for Ruby 1.8: on Windows they ship a mkxp-z built with
# Ruby 1.8.7 (or the RPG Maker XP player itself, Ruby 1.8.1). The Android player is Ruby 3.1, which refuses a few
# things 1.8 took. This preload runs after mkxp-z has read Data/Scripts.rxdata and before any section runs:
#
# - Each section is compiled here. When Ruby 3.1 refuses a line it is mended the 1.8 way and compiled again: a byte
#   escape in a regexp ("invalid multibyte escape"), "when x:" for "when x then", "f (a, b)" for "f(a, b)", "next"
#   outside a block (1.8 returned) and "retry" outside a rescue (1.8 started the loop again). A section that still
#   won't compile is left as it was, so the game shows its own error. A proc whose body returns runs that body in a
#   lambda, as 1.8's proc was one.
# - The section's source in $RGSS_SCRIPTS becomes a one-line call that runs the compiled code, so nothing is parsed
#   twice. A game that loads its scripts from a folder (Bushido's Data/Scripts) goes through the same mending: its
#   "eval(code, nil, file)" is pointed here.
# - Methods 1.8 had and 3.1 dropped get back their 1.8 meaning, only where nothing else defines them.
module RopeawayRuby18
  COMPILED = []
  LOG = []

  module_function

  # The iseq of [src] named [name], mended line by line until it compiles (nil when it won't).
  def compile(src, name)
    iseq, text = mended(bytes(src.dup.force_encoding(Encoding::UTF_8)), name)
    return iseq unless iseq
    wrapped = proc_returns(text)
    return iseq if wrapped.equal?(text)
    again, = mended(wrapped, name)
    LOG << "#{name}: proc returns" if again
    again || iseq
  end

  # [iseq, the text it was made from] for [src], its lines mended as Ruby 3.1 complains ([nil, src] when it won't).
  def mended(src, name)
    lines = nil
    20.times do
      begin
        verbose, $VERBOSE = $VERBOSE, nil
        text = lines ? lines.join : src
        return [RubyVM::InstructionSequence.compile(text, name, name, 1), text]
      rescue SyntaxError => e
        lines ||= src.lines
        mended = false
        e.message.scan(/^#{Regexp.escape(name)}:(\d+): (.*)$/) do |no, why|
          i = no.to_i - 1
          next if i < 0 || i >= lines.size
          fixed = mend(lines[i], why)
          next if fixed.nil? || fixed == lines[i]
          LOG << "#{name}:#{no}: #{why.strip[0, 60]}"
          lines[i] = fixed
          mended = true
        end
        LOG << "#{name}: not mended: #{e.message.lines[0, 3].join}" unless mended
        return [nil, src] unless mended
      ensure
        $VERBOSE = verbose
      end
    end
    [nil, src]
  end

  AST = (RubyVM::AbstractSyntaxTree rescue nil)
  # Where "return" in a block means the method's own return (or a lambda's), not the block's.
  OWN_RETURN = %i[DEFN DEFS CLASS MODULE SCLASS LAMBDA].freeze

  # 1.8's Kernel#proc made a lambda, so a "return" in it left the proc (Essentials' Events.onAction+=proc{...} handlers
  # do that). Ruby 3's proc is Proc.new, where it raises LocalJumpError. Such a proc's body runs in a lambda here:
  # proc{|a| BODY} becomes proc{|a| lambda{ BODY }.call}, the same arguments and closure, return leaving the proc.
  def proc_returns(src)
    bin = src.b
    return src unless AST && bin =~ /\bproc\b/n && bin.include?('return')
    verbose, $VERBOSE = $VERBOSE, nil
    root = (AST.parse(src) rescue nil)
    $VERBOSE = verbose
    return src unless root
    bodies = []
    stack = [root]
    until stack.empty?
      n = stack.pop
      next unless n.is_a?(AST::Node)
      if proc_iter?(n)
        body = n.children[1].children[2]
        bodies << body if body.is_a?(AST::Node) && returns?(body)
      end
      stack.concat(n.children)
    end
    return src if bodies.empty?
    starts = [0]
    bin.scan(/\n/) { starts << $~.end(0) }
    edits = []
    bodies.each do |b|
      from = starts[b.first_lineno - 1] + b.first_column
      to = starts[b.last_lineno - 1] + b.last_column
      edits << [to, -from, ' }.call'] << [from, -from, 'lambda{ ']
    end
    edits.sort.reverse_each { |at, _, text| bin.insert(at, text) }
    bin.force_encoding(src.encoding)
  end

  def proc_iter?(n)
    return false unless n.type == :ITER
    call = n.children[0]
    call.is_a?(AST::Node) && %i[FCALL VCALL].include?(call.type) && call.children[0] == :proc
  end

  def returns?(n)
    return false unless n.is_a?(AST::Node)
    return true if n.type == :RETURN
    return false if OWN_RETURN.include?(n.type) || proc_iter?(n)
    return false if n.type == :ITER && n.children[0].is_a?(AST::Node) && n.children[0].children[0] == :lambda
    n.children.any? { |c| returns?(c) }
  end

  # 1.8's str[i] was a byte (an Integer). Ruby 3's is a one-character string, and wrapping String#[] would lose the
  # match data ($~) a regexp index leaves for its caller, so the forms these games read bytes with are written as
  # getbyte here: a file's read(n)[i] (Essentials' Ogg and WAV length readers) and StringInput#getc's @string[@pos]
  # (the in-memory file the dex data is read from, whose fgetb hands the byte on as a number).
  def bytes(src)
    if src.include?('.read(')
      src = src.gsub(/\.read\((\w*)\)\[(\w+)\]/) { ".read(#{$1}).getbyte(#{$2})" }
    end
    if src.include?('class StringInput')
      src = src.gsub(/(\bch\s*=\s*@string)\[\s*@pos\s*\]/) { "#{$1}.getbyte(@pos)" }
    end
    src
  end

  KEYWORDS = %w[if unless while until when and or not return elsif case in then do yield super defined?].freeze

  # [line] mended for the Ruby 3.1 complaint [why], or nil.
  def mend(line, why)
    if why.include?('invalid multibyte char') && !line.valid_encoding?
      # Text typed in Windows-1252 rather than UTF-8.
      line.dup.force_encoding(Encoding::Windows_1252).encode(Encoding::UTF_8)
    elsif why.include?('invalid multibyte escape')
      # /[\x7f-\x9f]/: 1.8 matched bytes; the same code points are what 1.8 meant in these games' text.
      line.gsub(/\\x([89a-fA-F][0-9a-fA-F])/) { "\\u00#{$1}" }
    elsif why.include?('Invalid next') || why.include?('Invalid break')
      line.sub(/\b(next|break)\b/, 'return')
    elsif why.include?('Invalid retry')
      line.sub(/\bretry\b/, 'next')
    elsif why =~ /unexpected ':'|unexpected tSYMBEG|unexpected label|unexpected symbol/ && line =~ /\bwhen\b/
      # "when 0: foo" (1.8) is "when 0 then foo".
      line.sub(/^(\s*when\b.*?)\s*(?<!:):(?!:)(?=\s|$)/, '\1 then')
    elsif why =~ /unexpected ','|unexpected '\)'|unexpected '\('|unexpected \( ?arg|tLPAREN_ARG/
      # "_INTL ("{1}", x)": 1.8 read the space as nothing.
      line.gsub(/([A-Za-z_]\w*[!?]?) +\(/) { KEYWORDS.include?($1) ? $& : "#{$1}(" }
    end
  end

  # Compiles every section of $RGSS_SCRIPTS and leaves a one-line call to its compiled code in its place.
  def prepare
    scripts = $RGSS_SCRIPTS
    return unless scripts.is_a?(Array)
    # The Main section; none when it is a loader of script files (Bushido's), whose own Main file comes through
    # eval_file.
    @main = scripts.rindex { |s| s.is_a?(Array) && s[1].to_s.strip == 'Main' } || scripts.size - 1
    @main = nil if scripts[@main].is_a?(Array) && scripts[@main][3].to_s.include?('RopeawayRuby18.eval_file')
    scripts.each_with_index do |s, i|
      next unless s.is_a?(Array) && s[3].is_a?(String)
      name = format('Section%03d', i)
      iseq = compile(s[3], name)
      next unless iseq
      COMPILED[i] = iseq
      s[3] = "RopeawayRuby18.run(#{i})"
    end
  end

  def run(i)
    # Before each section until the player is sized: a game can show a menu before its Main (Awakening's language
    # menu, in its pbSetUpSystem), after its Sprite_Resizer is in.
    fit_screen unless @fitted
    compat if i == @main
    COMPILED[i].eval
  end

  # Once, just before the game's Main runs (its section, or its Main file when it loads its scripts from a folder).
  def compat
    return if @compat_ran
    @compat_ran = true
    iseq = compile(compat_source, 'Ropeaway compat')
    iseq.eval if iseq
    save_folder
    temp_folder
    late_shims
    fit_screen
  rescue StandardError => e
    LOG << "compat: #{e.class}: #{e.message}"
  end

  # The player's own size, kept before the game's scripts answer Graphics.width and height themselves.
  REAL_SIZE = [(Graphics.method(:width) rescue nil), (Graphics.method(:height) rescue nil)].freeze

  # Older Essentials (Sprite_Resizer) draws for a size of its own (DEFAULTSCREENWIDTH x DEFAULTSCREENHEIGHT, 512x384
  # in most of these games) and sizes the player to it through pbSetResizeFactor, which keeps the player's resize as
  # Graphics.oldresizescreen. Some games check Kernel.respond_to?(:pbSetResizeFactor), which is false for a method
  # defined at the top level, and put an empty one in (GS Vitro), so the player stays at RPG Maker XP's 640x480 and
  # the game is drawn in its top-left corner. Here the player gets the size Sprite_Resizer would have asked for.
  def fit_screen
    return unless Graphics.respond_to?(:oldresizescreen) && REAL_SIZE.all?
    f = $ResizeFactor.is_a?(Numeric) && $ResizeFactor > 0 ? $ResizeFactor : 1.0
    w = ((Graphics.width.to_i + $ResizeOffsetX.to_f * 2) * f).round
    h = ((Graphics.height.to_i + $ResizeOffsetY.to_f * 2) * f).round
    return if w <= 0 || h <= 0 || [w, h] == REAL_SIZE.map(&:call)
    Graphics.oldresizescreen(w, h)
    @fitted = true
    LOG << "screen #{w}x#{h}"
  rescue Exception => e # mkxp-z's MKXPError is no StandardError
    LOG << "screen: #{e.class}: #{e.message}"
  end

  SAVE_NAME = /\AGame.*\.rxdata(\.bak)?\z/i

  # Older Essentials saves in Windows' Saved Games folder, else beside the game ("."). Android has no Saved Games, so
  # these games save in the game's folder, and when the player's folder can't be written (no All files access) they
  # can't save at all. There RTP.getSaveFolder answers with the app's folder for this game instead (RopeawaySaves,
  # written by MainActivity), and a save already in the game's folder is copied over first (never moved, never over
  # a save that is there).
  def save_folder
    return unless defined?(::RopeawaySaves) && defined?(::RTP) && ::RTP.respond_to?(:getSaveFolder)
    return if writable?('.')
    dir = ::RopeawaySaves::DIR.dup
    Dir.children('.').grep(SAVE_NAME).each do |f|
      to = File.join(dir, f)
      File.binwrite(to, File.binread(f)) unless File.exist?(to)
    end
    ::RTP.define_singleton_method(:getSaveFolder) { dir.dup }
    LooseFiles.dir = dir
    LooseFiles.game = Dir.pwd
    ::File.prepend(LooseFiles::OPEN) unless ::File.ancestors.include?(LooseFiles::OPEN)
    LOG << "saves in #{dir}"
  end

  # Some games write a small file of their own by its bare name beside the game, not through getSaveFolder (Opalo's
  # LastSave.dat, the slot played last, written as a new game starts): in a game folder that can't be written that
  # stopped the game with "Permission denied". Such a file goes to the saves' folder instead, and reading it takes
  # that copy when there is one, else the game's own. A path with a folder in it (Data/, Graphics/) is left alone.
  module LooseFiles
    WRITE = File::WRONLY | File::RDWR | File::CREAT | File::APPEND | File::TRUNC

    class << self
      attr_accessor :dir, :game

      def path(name, mode, opts)
        return name unless @dir && name.is_a?(String) && !name.empty? && name !~ %r{[/\\:]} && Dir.pwd == @game
        to = File.join(@dir, name)
        writes?(mode.nil? ? opts[:mode] : mode) || File.exist?(to) ? to : name
      end

      def writes?(mode)
        case mode
        when String then mode.split(':', 2)[0].match?(/[wa+]/)
        when Integer then (mode & WRITE) != 0
        else false
        end
      end
    end

    # File.open, File.new and Kernel#open of a path all come through File#initialize.
    OPEN = Module.new do
      def initialize(*args, **opts, &blk)
        args[0] = RopeawayRuby18::LooseFiles.path(args[0], args[1], opts) unless args.empty?
        super(*args, **opts, &blk)
      end
    end
  end

  # Bushido's Main stops the game when the graphics chip's largest picture is under 16384 pixels a side
  # ("WeakHardwareError: Your GPU is too old"), which many phones' chips (and the emulator's) are at 8192. The player
  # draws a picture too big for the chip a piece at a time, and a tileset taller than that is drawn tile by tile
  # (late_shims), so the game runs there: the check is left out, its lines kept blank so the line numbers stay.
  GPU_CHECK = /^[ \t]*if[ \t]+mkxp\?[ \t]*&&[ \t]*Bitmap\.max_size[ \t]*<[ \t]*0x4000[ \t]*\r?\n[^\n]*WeakHardwareError[^\n]*\n[ \t]*end[ \t]*\r?$/

  def without_gpu_check(code)
    return code unless code.include?('WeakHardwareError')
    out = code.sub(GPU_CHECK) { |m| m.gsub(/[^\n]/, '') }
    LOG << 'GPU size check left out' unless out == code
    out
  end

  # The game's title, from the Game.ini beside it ('' when there is none).
  def game_title
    File.binread('Game.ini')[/^Title=(.*?)\r?$/i, 1].to_s.strip
  rescue StandardError
    ''
  end

  # The games whose typed name entry takes the phone's keyboard (see late_shims).
  def phone_name_entry?(title)
    %w[Bushido Awakening].any? { |g| title.include?(g) }
  end

  # Shims for classes the games define themselves, so made once their scripts have run.
  def late_shims
    # Marshal.load read a 1.8 reader through getc; Ruby 3's wants getbyte (Essentials' in-memory StringInput).
    if Object.const_defined?(:StringInput) && !::StringInput.method_defined?(:getbyte)
      ::StringInput.class_eval do
        def getbyte; c = getc; c.is_a?(String) ? c.ord : c; end
      end
    end
    # An event's script runs through eval, past the mending: "enable_random ()" called it with no argument in 1.8
    # and passes nil in Ruby 3 (Africanvs' intro). The event's script lines are mended as the event starts.
    if Object.const_defined?(:Interpreter) && ::Interpreter.method_defined?(:setup)
      ::Interpreter.prepend(Module.new do
        def setup(list, *rest)
          RopeawayRuby18.event_scripts(list)
          super
        end
      end)
    end
    # The Windows registry reader the games only define on the old player; they still ask it for the language.
    unless Object.const_defined?(:MiniRegistry)
      registry = Module.new
      { HKEY_CLASSES_ROOT: 0x80000000, HKEY_CURRENT_USER: 0x80000001, HKEY_LOCAL_MACHINE: 0x80000002,
        HKEY_USERS: 0x80000003 }.each { |k, v| registry.const_set(k, v) }
      registry.define_singleton_method(:get) { |_key, _path, _name, default = nil, *_| default }
      Object.const_set(:MiniRegistry, registry)
    end
    # MGC's H-Mode7 (Insurgence's flying maps, "[HM7]" in the map's name) is drawn by a Windows DLL that can't run
    # here: those maps are drawn as ordinary maps, as the desktop does (linux/pc_rgss_standins.rb).
    if Object.const_defined?(:Game_System) && ::Game_System.method_defined?(:hm7)
      ::Game_System.class_eval do
        def hm7; false; end
        def hm7=(_on); @hm7 = false; end
      end
      LOG << 'Mode 7 maps drawn flat'
    end

    # Essentials' own tilemap (CustomTilemap) shows each tile straight from the tileset. A tileset taller than the
    # graphics chip takes (Insurgence's outdoor sets, up to 35616 pixels) can't be shown that way on this player
    # ("not supported for mega surfaces"), but tiles can still be copied out of it: that tilemap then copies each
    # tile into a bitmap of its own, as it does for tiles of another size.
    if Object.const_defined?(:CustomTilemap) &&
       (::CustomTilemap.method_defined?(:getRegularTile) || ::CustomTilemap.private_method_defined?(:getRegularTile))
      ::CustomTilemap.prepend(Module.new do
        def getRegularTile(sprite, id)
          super
        rescue Exception => e # mkxp-z's MKXPError is no StandardError
          raise if @diffsizes || !e.message.to_s.include?('mega surfaces')
          @diffsizes = true
          super
        end
      end)
      LOG << 'tall tilesets drawn tile by tile'
    end

    # Essentials' typed name entry (Window_TextEntry_Keyboard, Bushido's default) reads each key from Windows
    # (ToUnicode, which can't answer here), so a touch screen typed only the C button's letter and had no Enter to
    # finish the name. While that entry is open, so is the phone's keyboard: what is typed on it goes in, and its
    # Enter and delete keys work as a computer's do. The game's own letter keys are left out then, so nothing is typed
    # twice. Only the games played with it so far (Bushido, Awakening): the others with this entry (Insurgence, Opalo,
    # Realidea) haven't been yet.
    if phone_name_entry?(game_title) && RopeawayKeys::NATIVE_TYPING && Object.const_defined?(:Window_TextEntry_Keyboard) &&
       ::Window_TextEntry_Keyboard.method_defined?(:insert)
      keys = %i[LEFT RIGHT BACKSPACE ENTER ESC].select { |k| ::Input.const_defined?(k) }.map { |k| ::Input.const_get(k) }
      ::Window_TextEntry_Keyboard.prepend(Module.new do
        define_method(:update) do
          return super() unless active && !disposed? && RopeawayKeys.typing(true)
          text = RopeawayKeys.typed
          unless text.empty?
            text.each_char { |ch| insert(ch) if ch.ord >= 32 }
            return
          end
          return super() if keys.any? { |k| ::Input.repeat?(k) }
          @frame = ((@frame || 0) + 1) % 20
          refresh if (@frame % 10).zero?
        end

        def dispose(*a)
          RopeawayKeys.typing(false)
          super
        end
      end)
      LOG << 'name entry typed on the phone keyboard'
    end
    # Bushido copies its fonts into Windows' font folder before the load screen, and where it can't, says so in two
    # messages every time. The player reads the fonts from the game's own Fonts folder, so nothing needs installing.
    if Object.const_defined?(:FontInstaller) && ::FontInstaller.respond_to?(:install)
      ::FontInstaller.define_singleton_method(:install) { |*_| nil }
      LOG << 'font install skipped'
    end
  end

  EMPTY_CALL = /(\b[A-Za-z_]\w*[?!]?) \(\)/

  # "f ()" in an event's script lines reads as "f()" (a keyword before the brackets is left alone).
  def event_scripts(list)
    return unless list.is_a?(Array)
    list.each do |c|
      next unless c.respond_to?(:code) && c.respond_to?(:parameters)
      text = case c.code
             when 355, 655 then c.parameters[0]
             when 111 then c.parameters[1] if c.parameters[0] == 12
             end
      next unless text.is_a?(String) && text.include?(' ()')
      text.gsub!(EMPTY_CALL) { KEYWORDS.include?($1) ? $& : "#{$1}()" }
    end
  rescue StandardError => e
    LOG << "event scripts: #{e.class}: #{e.message}"
  end

  # Windows always has a TEMP folder, and the games step into it (Dir.chdir(ENV["TEMP"]) to unpack a GIF); Android
  # has none.
  def temp_folder
    dir = ENV['TEMP'] || ENV['TMP'] || ENV['TMPDIR']
    dir = (defined?(::RopeawaySaves) ? ::RopeawaySaves::DIR : '.') unless dir && File.directory?(dir)
    ENV['TEMP'] ||= dir
    ENV['TMP'] ||= dir
  end

  def writable?(dir)
    probe = File.join(dir, '.ropeaway-write-test')
    File.binwrite(probe, '')
    File.delete(probe)
    true
  rescue SystemCallError
    false
  end

  # The player's own Graphics.snap_to_bitmap, kept before the game's scripts replace it.
  SNAP = (Graphics.method(:snap_to_bitmap) rescue nil)
  SHIPPED_MARK = 'SUPER TILEMAP VERTICAL WRAPPER THING'

  # The Ruby 1.8 mkxp-z these games ship on Windows runs a script of its own just before the game's Main section: it
  # gives Graphics.snap_to_bitmap back to the player (the games' scripts replace it with a Windows DLL call, or nil)
  # and draws a tileset taller than the graphics card takes. That script is read from the game's own player program
  # when it's beside the game (never copied here); the snapshot part is done either way. A game made for the original
  # RPG Maker XP player (Insurgence) has no such program: the one of a game in the next folder is read instead, as the
  # desktop runs such a game on a neighbour's player (pc_game.h).
  def compat_source
    code = SNAP ? "module Graphics\n  def self.snap_to_bitmap(*a)\n    RopeawayRuby18::SNAP.call(*a)\n  end\nend\n" : ''
    code + shipped_compat.to_s
  end

  def shipped_compat
    return nil if Object.const_defined?(:VWrap) # the game has the same script among its own (Empire)
    (Dir.glob('*.exe') + Dir.glob('../*/*.exe')).each do |exe|
      next unless (4 << 20..64 << 20).cover?(File.size(exe))
      bin = File.binread(exe)
      at = bin.index(SHIPPED_MARK) or next
      from = bin.rindex("\0", at).to_i + 1
      to = bin.index("\0", at) || bin.size
      return bin[from...to].force_encoding(Encoding::UTF_8).gsub('Graphics.mkxp_snap_to_bitmap', 'RopeawayRuby18::SNAP.call')
    end
    nil
  rescue StandardError
    nil
  end

  # A game's own script loader: eval(code, nil, file) at the top level, mended the same way.
  def eval_file(code, file)
    compat if File.basename(file.to_s, '.rb') =~ /(\A|[_ ])Main\z/
    code = without_gpu_check(code.to_s)
    iseq = compile(code, file.to_s)
    return TOPLEVEL_BINDING.eval(code, file.to_s) unless iseq
    iseq.eval
  end

  # [src] with eval(code, nil, file) calls on whole script files sent to eval_file.
  def loader(src)
    return src unless src.include?('eval(') && src =~ /Dir\.(foreach|glob|entries|\[\])/
    src.gsub(/\beval\(\s*([a-z_]\w*)\s*,\s*nil\s*,\s*([a-z_]\w*)\s*\)/) { "RopeawayRuby18.eval_file(#{$1}, #{$2})" }
  end
end

# Methods Ruby 1.8 had, back with their 1.8 meaning where nothing defines them.
class Object
  def type; self.class; end unless method_defined?(:type)
  # 1.8's Object#id (object_id): nil.id was 4, not an error (Opalo's shadows compare a missing map's id).
  def id; object_id; end unless method_defined?(:id)
end

class Array
  def nitems; count { |x| !x.nil? }; end unless method_defined?(:nitems)
  def indexes(*i); values_at(*i); end unless method_defined?(:indexes)
  def indices(*i); values_at(*i); end unless method_defined?(:indices)
  def choice; sample; end unless method_defined?(:choice)
end

class Hash
  def index(v); key(v); end unless method_defined?(:index)
  def indexes(*k); values_at(*k); end unless method_defined?(:indexes)
  def indices(*k); values_at(*k); end unless method_defined?(:indices)
end

class String
  def each(*a, &b); each_line(*a, &b); end unless method_defined?(:each)
end

# Some games (Opalo, Realidea) alias String#getbyte, setbyte and bytesize to [], []= and size, the same thing in 1.8.
# In Ruby 3 they aren't (a one-character string, the length in characters), so the real ones stay in front.
String.prepend(Module.new do
  %i[getbyte setbyte bytesize].each do |m|
    native = String.instance_method(m)
    define_method(m) { |*a| native.bind_call(self, *a) }
  end
end)

# The original RPG Maker XP player's Ruby (1.8.1) gave an array back from map or collect without a block, where Ruby 3
# gives an Enumerator (Insurgence indexes it). An Enumerator reads by index as that array did.
class Enumerator
  def [](*a); to_a[*a]; end unless method_defined?(:[])
end

class << File
  def exists?(f); exist?(f); end unless method_defined?(:exists?)
end

# Opening a folder as a file failed on Windows with EACCES, which the games rescue ("does this picture exist?" with
# an empty name gives "Graphics/Characters/"). Ruby 3 raises EISDIR there, and Android opens the folder and fails on
# the read: answer as Windows did.
class File
  prepend(Module.new do
    def initialize(*args, **opts, &blk)
      path = args[0]
      if (path.is_a?(String) || path.respond_to?(:to_path)) && File.directory?(path)
        raise Errno::EACCES, path.to_s
      end
      super(*args, **opts, &blk)
    end
  end)
end

class << Dir
  def exists?(f); exist?(f); end unless method_defined?(:exists?)
end

class << Thread
  # 1.8's green threads: "critical" stopped the others. One Ruby thread runs at a time here anyway.
  def critical; @ropeaway_critical || false; end unless method_defined?(:critical)
  def critical=(v); @ropeaway_critical = v; end unless method_defined?(:critical=)
end

# Essentials' LargePlane (v15 to v18) never calls Plane's initialize, then calls its dispose: the 1.8 player let that
# be, this one raises "No instance data". Disposing what was never made is nothing to do.
%w[Plane Sprite Window Viewport Tilemap].each do |name|
  klass = (Object.const_get(name) rescue nil)
  next unless klass.is_a?(Class) && klass.method_defined?(:dispose)
  klass.class_eval do
    alias_method :ropeaway_dispose, :dispose
    def dispose(*a)
      ropeaway_dispose(*a)
    rescue Exception => e # mkxp-z's MKXPError is no StandardError
      raise unless e.message.include?('No instance data')
    end
  end
end

# The oldest Essentials (Insurgence) replace Input with their own, which asks Windows for each key (GetAsyncKeyState,
# GetKeyState, GetKeyboardState through Win32API) and never runs the player's Input.update; the Win32API stand-in
# answered 0, so no button reached the game. Those calls are answered from the player's own keys here (the touch
# buttons and a controller press keys too), and when the game's Input never runs the player's update, it is run here,
# once a frame, so the keys stay current. A game on the player's own Input keeps its update as it was.
module RopeawayKeys
  # The player's own update and key test, kept before the game replaces them (Insurgence redefines both).
  NATIVE_PRESS = (defined?(::Input) && ::Input.respond_to?(:pressex?) ? (::Input.method(:pressex?) rescue nil) : nil)
  NATIVE_UPDATE = (NATIVE_PRESS ? (::Input.method(:update) rescue nil) : nil)
  # The player's text entry (the phone's keyboard), for a game whose typing asks Windows for each key.
  NATIVE_TYPING = (defined?(::Input) && ::Input.respond_to?(:text_input=) && ::Input.respond_to?(:gets) ?
                   ([::Input.method(:text_input=), ::Input.method(:gets)] rescue nil) : nil)
  @native = -2 # the frame the player's update last ran through the game's Input
  @mine = -1   # the frame it last ran here

  class << self
    attr_accessor :native

    # Opens or closes the phone's keyboard; opening it drops anything typed before.
    def typing(on)
      return false unless NATIVE_TYPING
      return true if @typing == on
      @typing = on
      NATIVE_TYPING[0].call(on)
      NATIVE_TYPING[1].call if on
      true
    rescue StandardError
      false
    end

    # What was typed on it since the last frame.
    def typed
      NATIVE_TYPING ? NATIVE_TYPING[1].call.to_s : ''
    rescue StandardError
      ''
    end

    def frame
      defined?(::Graphics) && ::Graphics.respond_to?(:frame_count) ? ::Graphics.frame_count : 0
    end

    def fresh
      f = frame
      return if @native >= f - 1 || @mine == f
      @mine = f
      NATIVE_UPDATE.call
    end

    # A controller presses the keys RPG Maker's own controls name for each button (A: Shift, B: Esc, C: Enter, X: A,
    # Y: S, Z: D, L: Q, R: W). A game whose Input names other keys for a button (its buttonToKey: Awakening's X is E,
    # Empire's R is S, Opalo's A is the A key) also takes the controller's key for it, if no other button has that key.
    PAD = { A: 0x10, B: 0x1B, C: 0x0D, X: 0x41, Y: 0x53, Z: 0x44, L: 0x51, R: 0x57 }.freeze
    PAD_FILE = __FILE__

    def pad_keys
      f = frame
      return if @pad_frame == f
      @pad_frame = f
      return unless ::Input.respond_to?(:buttonToKey)
      own = ::Input.method(:buttonToKey)
      return if own.source_location && own.source_location[0] == PAD_FILE
      buttons = PAD.keys.select { |b| ::Input.const_defined?(b, false) }.map { |b| [::Input.const_get(b, false), PAD[b]] }
      bound = buttons.flat_map { |btn, _| Array(own.call(btn)) }
      extra = {}
      buttons.each { |btn, vk| extra[btn] = vk unless bound.include?(vk) }
      ::Input.define_singleton_method(:buttonToKey) do |button, *rest|
        keys = own.call(button, *rest)
        vk = extra[button]
        vk && keys.is_a?(Array) && !keys.include?(vk) ? keys + [vk] : keys
      end
    rescue StandardError
      nil
    end

    # GetAsyncKeyState / GetKeyState: the high bit while the key [vk] is down.
    def state(vk)
      pad_keys
      fresh
      NATIVE_PRESS.call(vk.to_i & 0xff) ? 0x8000 : 0
    rescue StandardError
      0
    end

    # GetKeyboardState: [buf]'s 256 bytes, 0x80 for each key down.
    def keyboard(buf)
      return 0 unless buf.is_a?(String) && buf.bytesize >= 256
      fresh
      256.times { |vk| buf.setbyte(vk, (vk > 0 && NATIVE_PRESS.call(vk)) ? 0x80 : 0) }
      1
    rescue StandardError
      0
    end
  end
end

if RopeawayKeys::NATIVE_UPDATE && defined?(::Win32API)
  module Input
    def self.update(*a)
      RopeawayKeys.native = RopeawayKeys.frame
      RopeawayKeys::NATIVE_UPDATE.call(*a)
    end
  end

  Win32API.prepend(Module.new do
    def call(*a)
      case @func
      when 'GetAsyncKeyState', 'GetKeyState' then RopeawayKeys.state(a[0])
      when 'GetKeyboardState' then RopeawayKeys.keyboard(a[0])
      else super
      end
    end

    def Call(*a)
      call(*a)
    end
  end)
end

Fixnum = Integer unless defined?(Fixnum)
Bignum = Integer unless defined?(Bignum)

if $RGSS_SCRIPTS.is_a?(Array)
  $RGSS_SCRIPTS.each { |s| s[3] = RopeawayRuby18.loader(s[3]) if s.is_a?(Array) && s[3].is_a?(String) }
  RopeawayRuby18.prepare
end
