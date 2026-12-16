# encoding: utf-8
# Ropeaway: a fan game that stops with an error says why on Android.
# On a PC, mkxp-z shows a message box when the game's own scripts end in an error nothing caught ("Script 'Main' line
# 1: SomeError occurred." and the error's message). On Android that box often never showed, so the game just closed
# (Bushido's "your GPU is too old" check looked like a silent exit). This preload, the first, waits at the very end
# (at_exit): when the scripts ended in an error, it writes the error's class, message and backtrace to
# <game>-error.log beside the game's saves (RopeawayFanError::LOG, set by MainActivity) and asks the app to show the
# same text over the game until A or a tap (the bridge's "fan_error", which returns once the player closes it). A
# normal quit (exit, the app's Quit, mkxp-z's reset) shows nothing.
#
# Most Essentials games catch the error their Main ends in themselves: Main's `pbCriticalCode { mainFunctionDebug }`
# (always in GS Vitro and Rejuvenation, in debug mode in the others) rescues it, and the game's pbPrintException writes
# its errorlog.txt and prints the error. On a PC that print is the game's message box, then the game closes, or sits on
# its last picture until F12 (Reborn and Rejuvenation loop there on purpose). On Android the game sat on that picture
# with nothing to press. Here the game's own handler still runs as before; then the same screen and log as above
# follow, and the game ends. A pbCriticalCode anywhere else (the debug editors) is left to the game.
module RopeawayFanError
  # Backtrace lines on the screen (the log has them all).
  SHOWN = 10
  # Errors that are a way of ending, not a failure.
  QUIET = %w[SystemExit SignalException Interrupt Reset].freeze

  module_function

  # [e] is an error the game ended with, not a quit.
  def failure?(e)
    return false unless e.is_a?(Exception)
    e.class.ancestors.each { |c| return false if QUIET.include?(c.name.to_s) }
    true
  end

  # The script section's name for a backtrace [file]: mkxp-z names sections "Section012" (RGSS1 and 2), "{0012}"
  # (RGSS3) or "012:Name" (useScriptNames); a script file of the game's own is shown from its folder.
  def place(file, scripts = (defined?($RGSS_SCRIPTS) ? $RGSS_SCRIPTS : nil))
    file = file.to_s
    if file =~ /\A(?:Section(\d+)|\{(\d+)\})\z/
      i = ($1 || $2).to_i
      name = scripts.is_a?(Array) && scripts[i].is_a?(Array) ? scripts[i][1].to_s : ''
      return name.empty? ? file : text(name)
    end
    return $1 if file =~ /\A\d+:(.+)\z/m
    here = (Dir.pwd rescue '') + '/'
    file.start_with?(here) ? file[here.size..-1] : file
  end

  # A backtrace [line] with its section named ("Main:12:in `update'").
  def line(entry, scripts = (defined?($RGSS_SCRIPTS) ? $RGSS_SCRIPTS : nil))
    s = text(entry)
    return s unless s =~ /\A(.*?):(\d+)(:.*)?\z/m
    "#{place($1, scripts)}:#{$2}#{$3}"
  end

  # [s] as valid UTF-8 text.
  def text(s)
    s = s.to_s.dup
    s.force_encoding('UTF-8')
    s.valid_encoding? ? s : s.scrub('?')
  end

  # Ropeaway's own steps between the player and a section (ruby18.rb compiles each section and runs it; this file's
  # pbCriticalCode below sits between the game's handler and its Main).
  OWN = %r{/patch_ruby18\.rb:\d+:in [`'](?:RopeawayRuby18\.)?(?:eval|run|eval_file)'\z|[/\\](?:patch_)?fan_error\.rb:\d+:}

  # The backtrace, named, without the player's own last entry (its eval of the section) and Ropeaway's steps.
  # Only plain indexing here and below: the games' scripts replace core methods (GS Vitro's Array#first takes no
  # count), so first(n), each_with_index and the like can fail at the very end.
  def trace(e, scripts = (defined?($RGSS_SCRIPTS) ? $RGSS_SCRIPTS : nil))
    bt = []
    (e.backtrace || []).each { |b| bt.push(line(b, scripts)) unless b.to_s =~ OWN }
    bt.pop if bt.size > 1 && bt[-1] =~ /in [`'](Kernel#)?eval'\z/
    bt
  end

  # What the screen shows, the way the desktop's message box says it, then the first backtrace lines.
  def report(e, scripts = (defined?($RGSS_SCRIPTS) ? $RGSS_SCRIPTS : nil), shown = SHOWN)
    bt = trace(e, scripts)
    msg = text(e.message).gsub(/(?:Section\d+|\{\d+\})(?=:\d)/) { |f| place(f, scripts) }
    # A script that can't be read (SyntaxError) names its place in the message; any other error, in its backtrace.
    at = e.is_a?(SyntaxError) && msg =~ /\A(.+?):(\d+):/ ? [$1, $2] : (bt[0].to_s =~ /\A(.*?):(\d+)/m ? [$1, $2] : nil)
    where = at ? "Script '#{at[0]}' line #{at[1]}: " : ''
    out = "#{where}#{e.class} occurred.\n\n#{msg.strip}"
    unless bt.empty?
      out << "\n"
      i = 0
      while i < bt.size && i < shown
        out << "\n" << (i == 0 ? bt[i] : "from #{bt[i]}")
        i += 1
      end
      out << "\n(#{bt.size - shown} more in the log)" if bt.size > shown
    end
    out
  end

  # The least that can be said when [report] itself fails: the error's class and message.
  def plain(e)
    "#{e.class} occurred.\n\n#{text(e.message)}"
  rescue Exception
    'The game stopped with an error.'
  end

  # The log: the time, the screen's text, then the whole backtrace.
  def log_text(e, scripts = (defined?($RGSS_SCRIPTS) ? $RGSS_SCRIPTS : nil), body = nil)
    bt = trace(e, scripts)
    out = "#{Time.now.strftime('%Y-%m-%d %H:%M:%S')}\n#{body || report(e, scripts)}\n"
    if bt.size > SHOWN
      out << "\nBacktrace:\n"
      bt.each { |b| out << b << "\n" }
    end
    out
  end

  # Writes the log at the first of [paths] that can be written; the path written, or nil.
  def write_log(body, paths)
    paths.compact.each do |p|
      begin
        File.open(p, 'wb') { |f| f.write(body) }
        return p
      rescue StandardError
        next
      end
    end
    nil
  end

  def paths
    [(LOG if const_defined?(:LOG)), (LOG_FALLBACK if const_defined?(:LOG_FALLBACK))]
  end

  # The app's screen for [body]; returns once the player closes it. Nothing without the app (a test, the desktop).
  def show(body)
    return false unless defined?(::Android) && ::Android.respond_to?(:bridge)
    ::Android.bridge('fan_error', body)
    true
  end

  # At the end: [e] is what the scripts ended with ($!), or what the game's handler around its Main caught.
  def finish(e)
    return nil if @shown || !failure?(e)
    body = (report(e) rescue plain(e))
    written = write_log((log_text(e, $RGSS_SCRIPTS, body) rescue "#{body}\n"), paths)
    $stderr.puts("Ropeaway: the game stopped with #{e.class}#{written ? ", written to #{written}" : ''}") rescue nil
    @shown = show(written ? "#{body}\n\nSaved in #{File.join(File.basename(File.dirname(written)), File.basename(written))}." : body)
    body
  rescue Exception # the end of the game must never fail here
    nil
  end

  # True when the screen was shown (the player has closed it since).
  def shown?
    @shown ? true : false
  end

  # True when [locations] (caller_locations(1, 1) in pbCriticalCode) is the game's mainFunction.
  def main?(locations)
    l = locations.is_a?(Array) ? locations[0] : nil
    l && l.label.to_s =~ /(?:\A|[#.])mainFunction\z/ ? true : false
  rescue Exception
    false
  end

  # This file's own steps in a backtrace (the pbCriticalCode below and its block).
  MINE = %r{[/\\](?:patch_)?fan_error\.rb:\d+:}

  # [e]'s backtrace without this file's steps, before the game's handler prints it in its own box.
  def unseen(e)
    bt = e.backtrace
    return nil unless bt.is_a?(Array)
    kept = []
    bt.each { |b| kept.push(b) unless b.to_s =~ MINE }
    e.set_backtrace(kept) if kept.size != bt.size
    nil
  rescue Exception
    nil
  end

  # The game's handler around its Main has reported [e] its own way: the screen and the log follow, then the game
  # ends (once the screen was shown; else, with no app to show it, the game goes on as it would have).
  def handled(e)
    return nil unless failure?(e)
    finish(e)
    raise SystemExit.new(0) if shown?
    nil
  end

  # In front of the game's own pbCriticalCode (a method of Object the game defines later; Object's own comes after a
  # prepended one, so `super` reaches it). It sees the error leave the game's block on the way to the game's rescue.
  CRITICAL = Module.new do
    private

    def pbCriticalCode(*args, &blk)
      return super unless blk && RopeawayFanError.main?(caller_locations(1, 1))
      caught = nil
      ret = super(*args) do |*a|
        begin
          blk.call(*a)
        rescue Exception => e
          caught = e
          RopeawayFanError.unseen(e)
          raise
        end
      end
      RopeawayFanError.handled(caught) if caught
      ret
    end
  end
end

Object.prepend(RopeawayFanError::CRITICAL)
at_exit { RopeawayFanError.finish($!) }
