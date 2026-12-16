# The Android fan-game player's last word (fangame/src/main/assets/patches/fan_error.rb): when a game's scripts end
# in an error nothing caught, the error's class, message and first backtrace lines (sections named) go to
# <game>-error.log and to the app's screen (Android.bridge 'fan_error'); a quit (exit, mkxp-z's reset) shows nothing.
#   ruby test_fangame_fan_error.rb <path to fan_error.rb>
require 'rbconfig'
require 'tmpdir'

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

def check_has(what, text, part)
  return if text.to_s.include?(part)
  $fails += 1
  puts "FAIL #{what}: #{part.inspect} not in #{text.inspect}"
end

PATCH = File.expand_path(ARGV.fetch(0))
SCRIPTS = [[0, 'Settings', ''], [1, 'Scene_Map', ''], [2, 'Main', '']].freeze

# The checks below call the module itself; at_exit is checked in a game of its own further down.
module RopeawayFanError; end
load PATCH

class WeakHardwareError < StandardError; end
class Reset < Exception; end # mkxp-z's F12

def raised(code, file)
  eval(code, nil, file)
  nil
rescue Exception => e
  e
end

F = RopeawayFanError
check('an error is a failure', F.failure?(RuntimeError.new('x')), true)
check('a script error is a failure', F.failure?(SyntaxError.new('x')), true)
check('exit is not', F.failure?(SystemExit.new), false)
check('an interrupt is not', F.failure?(Interrupt.new), false)
check("mkxp-z's reset is not", F.failure?(Reset.new), false)
check('nothing is not', F.failure?(nil), false)

check('RGSS1 section', F.place('Section002', SCRIPTS), 'Main')
check('RGSS3 section', F.place('{0001}', SCRIPTS), 'Scene_Map')
check('named section', F.place('001:Scene_Map', SCRIPTS), 'Scene_Map')
check('a section past the list', F.place('Section009', SCRIPTS), 'Section009')
check("the game's own file", F.place("#{Dir.pwd}/Data/Scripts/999_Main.rb", SCRIPTS), 'Data/Scripts/999_Main.rb')

e = raised("\n\nraise WeakHardwareError, 'Your GPU is too old. Max Texture size: 8192'", 'Section002')
r = F.report(e, SCRIPTS)
check('the first line, as the desktop says it', r.lines.first.chomp, "Script 'Main' line 3: WeakHardwareError occurred.")
check_has('the message', r, "\n\nYour GPU is too old. Max Texture size: 8192\n\n")
check_has('the backtrace, named', r, "\n\nMain:3:in ")
# mkxp-z runs each section with eval from C: the backtrace ends in that eval, which says nothing.
e = WeakHardwareError.new('x')
e.set_backtrace(["Section002:3:in `<main>'", "ruby:1:in `eval'"])
check("the player's eval is left out", F.trace(e, SCRIPTS), ["Main:3:in `<main>'"])
# A Ruby 1.8 game: ruby18.rb's compiled section sits between the player and the section.
e.set_backtrace(["Section002:1:in `<compiled>'", '/data/user/0/x/files/runtime/patch_ruby18.rb:174:in `eval\'',
                 '/data/user/0/x/files/runtime/patch_ruby18.rb:174:in `run\'', "Section002:1:in `<main>'", "-e:in `eval'"])
check("Ropeaway's own steps are left out", F.trace(e, SCRIPTS), ["Main:1:in `<compiled>'", "Main:1:in `<main>'"])

e = raised("def deep(n); n.zero? ? raise(ArgumentError, 'boom') : deep(n - 1); end\ndeep(14)", 'Section001')
r = F.report(e, SCRIPTS, 10)
check('ten lines shown', r.lines.count { |l| l.start_with?('from ') }, 9)
check_has('the rest is in the log', r, 'more in the log)')
check_has('the log has every line', F.log_text(e, SCRIPTS), "\nBacktrace:\n")

e = raised('def broken(', 'Section001')
r = F.report(e, SCRIPTS)
check('a script that cannot be read names its section', r.lines.first.chomp, "Script 'Scene_Map' line 1: SyntaxError occurred.")

e = RuntimeError.new("caf\xC3".b)
e.set_backtrace(["Section000:1:in `<main>'"])
r = F.report(e, SCRIPTS)
check('broken text still shows', [r.valid_encoding?, r.include?('caf?')], [true, true])

Dir.mktmpdir do |dir|
  missing = File.join(dir, 'no such folder', 'x-error.log')
  saves = File.join(dir, 'x-error.log')
  check('the second place when the first cannot be written', F.write_log('text', [missing, saves]), saves)
  check('nowhere to write', F.write_log('text', [missing]), nil)

  # A game of its own: the preload first, a section that fails, then the end (at_exit and $! for real).
  game = lambda do |section|
    log = File.join(dir, 'FanGames', 'Pokemon Test-error.log')
    seen = File.join(dir, 'bridge.txt')
    [log, seen].each { |f| File.delete(f) if File.exist?(f) }
    Dir.mkdir(File.dirname(log)) unless File.directory?(File.dirname(log))
    script = File.join(dir, 'game.rb')
    File.write(script, <<~RUBY)
      module RopeawayFanError; LOG = #{log.inspect}; end
      load #{PATCH.inspect}
      module Android
        def self.bridge(cmd, arg)
          File.write(#{seen.inspect}, cmd + "\\n" + arg)
          ''
        end
      end
      $RGSS_SCRIPTS = #{SCRIPTS.inspect}
      eval(#{section.inspect}, nil, 'Section002')
    RUBY
    ok = system(RbConfig.ruby, script, err: File::NULL)
    [ok, (File.read(log) if File.exist?(log)), (File.read(seen) if File.exist?(seen))]
  end

  ok, log, seen = game.call("x = 1\nraise WeakHardwareError, 'too old' rescue raise TypeError, 'no implicit conversion'")
  check('the game still ends as failed', ok, false)
  check_has('the log', log, "Script 'Main' line 2: TypeError occurred.\n\nno implicit conversion")
  check_has('the screen', seen, "fan_error\nScript 'Main' line 2: TypeError occurred.")
  check_has('the screen says where the log is', seen, 'Saved in FanGames/Pokemon Test-error.log.')

  # Older Essentials (GS Vitro) replaces Array#first with one that takes no count, and at_exit and exit with lists
  # of its own, before its error.
  _, log, seen = game.call(<<~SECTION)
    class Array; def first; self[0]; end; end
    module Kernel; def at_exit(&b); (@@later ||= []) << b; end; end
    def deep(n); n.zero? ? raise(TypeError, 'late') : deep(n - 1); end
    deep(12)
  SECTION
  check_has("a game that replaced the core's methods still says why", seen, "TypeError occurred.\n\nlate\n\nMain:3:in ")
  check_has('and the rest is in its log', log, "\nBacktrace:\n")

  ok, log, seen = game.call('exit')
  check('a game that quits', [ok, log, seen], [true, nil, nil])
  _, log, seen = game.call('exit 1')
  check('a game that quits with a code', [log, seen], [nil, nil])
  _, log, seen = game.call('$scene = nil')
  check('a game that ends', [log, seen], [nil, nil])

  # An Essentials game that catches its own error: Main's pbCriticalCode rescues it and pbPrintException logs and
  # prints it (mkxp-z's print is the message box), then the game waits for F12 forever (Reborn, Rejuvenation). Here
  # that wait gives up after a while and says so, the way the frozen picture never would.
  caught = lambda do |play, wait_for_f12: true|
    log = File.join(dir, 'FanGames', 'Pokemon Test-error.log')
    seen = File.join(dir, 'bridge.txt')
    box = File.join(dir, 'box.txt')
    errorlog = File.join(dir, 'errorlog.txt')
    frozen = File.join(dir, 'frozen.txt')
    [log, seen, box, errorlog, frozen].each { |f| File.delete(f) if File.exist?(f) }
    handlers = <<~SECTION
      class Array; def first; self[0]; end; end
      module Kernel; def at_exit(&b); (@@later ||= []) << b; end; end
      def pbPrintException(e)
        message = "Exception: \#{e.class}\\nMessage: \#{e.message}\\n"
        File.open(#{errorlog.inspect}, 'ab') { |f| f.write(message) }
        print("\#{message}\#{e.backtrace[0, 10].join("\\n")}\\nThis exception was logged in errorlog.txt.")
      end
      def pbCriticalCode
        ret = 0
        begin
          yield
          ret = 1
        rescue Exception
          e = $!
          if e.is_a?(Reset) || e.is_a?(SystemExit)
            raise
          else
            pbPrintException(e)
            raise Reset.new if e.is_a?(Hangup)
          end
        end
        return ret
      end
    SECTION
    scenes = <<~SECTION
      class Scene_Map
        def main
          #{play}
        end
      end
      def pbMapEditor
        pbCriticalCode { raise ArgumentError, 'editor' }
      end
    SECTION
    main = <<~SECTION
      def mainFunctionDebug
        $scene = Scene_Map.new
        $scene.main
      end
      def mainFunction
        pbCriticalCode { mainFunctionDebug }
        return 1
      end
      loop do
        retval = mainFunction
        break if retval == 1
      end
      #{wait_for_f12 ? "200.times { }\nFile.write(#{frozen.inspect}, 'frozen')\nexit 3" : ''}
    SECTION
    script = File.join(dir, 'caught.rb')
    File.write(script, <<~RUBY)
      module RopeawayFanError; LOG = #{log.inspect}; end
      load #{PATCH.inspect}
      class Reset < Exception; end
      class Hangup < Exception; end
      module Android
        def self.bridge(cmd, arg)
          File.write(#{seen.inspect}, cmd + "\\n" + arg)
          ''
        end
      end
      def print(*args)
        File.write(#{box.inspect}, args.join)
      end
      $RGSS_SCRIPTS = #{SCRIPTS.inspect}
      eval(#{handlers.inspect}, nil, 'Section000')
      eval(#{scenes.inspect}, nil, 'Section001')
      eval(#{main.inspect}, nil, 'Section002')
    RUBY
    ok = system(RbConfig.ruby, script, err: File::NULL)
    read = ->(f) { File.exist?(f) ? File.read(f) : nil }
    { ok: ok, log: read[log], seen: read[seen], box: read[box], errorlog: read[errorlog], frozen: read[frozen] }
  end

  r = caught.call("x = 1\nraise TypeError, 'no implicit conversion of nil into Integer'")
  check("the game's own handler still logs it", r[:errorlog], "Exception: TypeError\nMessage: no implicit conversion of nil into Integer\n")
  check_has("and still shows its own box", r[:box], 'This exception was logged in errorlog.txt.')
  check_has("with the game's own backtrace", r[:box], "Section002:3:in ")
  check("without Ropeaway's steps in it", r[:box].to_s.include?('fan_error.rb'), false)
  check_has('then the screen, as an error nothing caught', r[:seen], "fan_error\nScript 'Scene_Map' line 4: TypeError occurred.\n\nno implicit conversion of nil into Integer\n\nScene_Map:4:in ")
  check_has('with its backtrace', r[:seen], "\nfrom Main:3:in ")
  check('without Ropeaway in it', r[:seen].to_s.include?('fan_error.rb'), false)
  check_has('and where the log is', r[:seen], 'Saved in FanGames/Pokemon Test-error.log.')
  check_has('the log', r[:log], "Script 'Scene_Map' line 4: TypeError occurred.")
  check('the game ends instead of waiting on its picture', [r[:ok], r[:frozen]], [true, nil])

  r = caught.call("x = 1\nraise TypeError, 'late'", wait_for_f12: false)
  check('a game that closes after its box gets the screen too', [r[:ok], r[:seen].to_s.include?('late')], [true, true])

  r = caught.call("pbMapEditor\n$scene = nil", wait_for_f12: false)
  check("an error the game's editor catches is left to the game", [r[:ok], r[:box].to_s.include?('editor'), r[:seen], r[:log]], [true, true, nil, nil])

  r = caught.call('raise Reset', wait_for_f12: false)
  check("mkxp-z's reset goes on as before", [r[:box], r[:seen], r[:log]], [nil, nil, nil])

  r = caught.call("raise Hangup, 'slow'", wait_for_f12: false)
  check('a hang the game resets after is left to the game', [r[:seen], r[:log]], [nil, nil])

  r = caught.call('exit', wait_for_f12: false)
  check('a quit inside the handled Main', [r[:ok], r[:box], r[:seen], r[:log]], [true, nil, nil, nil])

  r = caught.call('$scene = nil')
  check('a game that ends well waits as it always did', [r[:seen], r[:log], r[:frozen]], [nil, nil, 'frozen'])
end

if $fails.zero?
  puts 'fan error: OK'
else
  exit 1
end
