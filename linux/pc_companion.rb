# PokeDaisy's companion for PC fan games (RPG Maker XP + Pokemon Essentials on mkxp-z). GPL-3.0, see ../NOTICE.
#
# PokeDaisy adds this file to the game's preloadScript list (in a mkxp.json of its own, the game's folder left as it
# is). It never changes the game: it reads the party, the place and the battle about twice a second and writes them
# as a small JSON to the path in POKEDAISY_PC_OUT, which PokeDaisy draws in the wings. It reads POKEDAISY_PC_CMD for
# the few things PokeDaisy asks of it (fast forward, instant text, zoom), and POKEDAISY_PC_PAD for the controller's
# buttons (PAD FEED). Every step is wrapped so a game this doesn't know can never crash or slow down because of it: a
# step that fails is left out, and one that keeps failing stops.
#
# Old Essentials ($Trainer, PBSpecies, integer ids), v19 and later ($player, GameData, symbols) and Reborn's own
# ($cache) are all read by asking what the objects answer to, never by version numbers.

module PokeDaisyCompanion
  OUT = ENV['POKEDAISY_PC_OUT']
  CMD = ENV['POKEDAISY_PC_CMD']
  LOG = ENV['POKEDAISY_PC_LOG'] # what failed, steps that were slow, the frame stats (PokeDaisy copies it to its log)
  # INPUT PATH (POKEDAISY_PC_INPUT): 'feed' answers Input's press?, trigger?, repeat?... from the pad (every game but
  # the four below); 'source' feeds the pad where the game reads its keys (Input.getstate) so its own Input does the
  # rest, or, on mkxp-z's own Input, answers from edges worked out once per Input.update with a repeat on the clock;
  # 'native' feeds nothing (PokeDaisy lets the game's player read the controller itself). LEAN (POKEDAISY_PC_LEAN):
  # the games that lagged (Indigo, Reminiscencia, Reborn, Rejuvenation) also get fewer lookups in the game while the
  # wings are filled (every game gets the calm ZOOM / WIDE VIEW, see apply_zoom).
  INPUT_PATH = %w[feed source native].include?(ENV['POKEDAISY_PC_INPUT'].to_s) ? ENV['POKEDAISY_PC_INPUT'].to_s : 'feed'
  LEAN = ENV['POKEDAISY_PC_LEAN'] == '1'
  @logged = 0
  @last = 0.0
  @lastText = nil
  @failures = Hash.new(0)
  @frames = 0
  @battle = nil
  @hookTries = 0
  @encMap = nil
  @encList = []
  @cmdStamp = nil
  @ff = 1
  @instantText = false
  @zoom = 0
  @zoomApplied = 0
  @baseSize = nil
  @shinyOdds = 0
  @slow = 0

  class << self
    def note(what, e)
      return unless LOG && @logged < 200
      @logged += 1
      File.open(LOG, 'a') { |f| f.puts "#{what}: #{e.class}: #{e.message} @ #{(e.backtrace || [])[0, 2].join(' < ')}" }
    rescue Exception
      nil
    end

    attr_accessor :battle, :ff, :instantText, :fighting, :menuOpen

    # A Ruby 1.8 player has no monotonic clock: asked once, not by an exception at every call.
    MONO = defined?(Process::CLOCK_MONOTONIC) && Process.respond_to?(:clock_gettime)

    def now
      MONO ? Process.clock_gettime(Process::CLOCK_MONOTONIC) : Time.now.to_f
    rescue StandardError
      Time.now.to_f
    end

    # SLOW STEPS: a step of PokeDaisy's that held the game more than 20 ms goes to the log (300 at most), so a game
    # that lags names the step it lags on.
    def timed(name)
      t = now
      r = yield
      ms = ((now - t) * 1000).round
      if ms > 20 && LOG && (@slowLogged || 0) < 300
        @slowLogged = (@slowLogged || 0) + 1
        log_line("slow: #{name} #{ms} ms at frame #{@frames}")
      end
      r
    end

    def log_line(text)
      File.open(LOG, 'a') { |f| f.puts text } if LOG
    rescue Exception
      nil
    end

    # FRAME STATS, every game: each Graphics.update's distance from the last, and how often the game ran
    # Input.update and PokeDaisy's wrappers in between. A line every 30 s (every 5 minutes after the first 10):
    # the median and 95th percentile frame, Input.update calls and wrapped calls per frame, the input mode and path.
    $pokedaisy_updates = 0
    $pokedaisy_calls = 0

    def frame_stat
      return unless LOG
      t = now
      unless @fsStart
        @fsStart = t
        @fsList = []
        @fsLines = 0
        @fsUpMax = 0
        @fsResizes = 0
        $pokedaisy_updates = $pokedaisy_calls = 0
        @fsLast = t
        return
      end
      @fsList << (t - @fsLast)
      @fsLast = t
      up = $pokedaisy_updates - (@fsUpSeen || 0)
      @fsUpSeen = $pokedaisy_updates
      @fsUpMax = up if up > @fsUpMax
      return if t - @fsStart < (@fsLines < 20 ? 30 : 300)
      stats_line(t)
    rescue Exception => e
      note(:stats, e)
    end

    STYLE_NAMES = { :calls => 'every answer wrapped', :lean => 'edges once per update, repeat by the clock',
                    :source => "through the game's getstate" }

    def stats_line(t)
      list = @fsList.sort
      n = list.size
      return if n == 0
      ms = lambda { |x| format('%.1f', x * 1000) }
      fr = (Graphics.frame_rate rescue 0).to_i
      slow = list.count { |x| x > 0.05 }
      log_line("stats: #{format('%.0f', t - @fsStart)} s, #{n} frames (#{format('%.1f', n / (t - @fsStart))}/s, " \
               "game asks #{fr}), frame median #{ms.call(list[n / 2])} ms, p95 #{ms.call(list[(n * 95) / 100])} ms, " \
               "max #{ms.call(list[-1])} ms, over 50 ms #{slow}; Input.update #{format('%.2f', $pokedaisy_updates.to_f / n)}" \
               "/frame (max #{@fsUpMax}), wrapped calls #{format('%.1f', $pokedaisy_calls.to_f / n)}/frame; " \
               "input #{@padMode || '?'}, path #{INPUT_PATH}#{@feedStyle ? " (#{STYLE_NAMES[@feedStyle]})" : ''}" \
               "#{LEAN ? ', lean extras' : ''}, screen resizes #{@fsResizes}")
      @fsLines += 1
      @fsStart = t
      @fsList = []
      @fsUpMax = 0
      @fsResizes = 0
      @fsUpSeen = $pokedaisy_updates = 0
      $pokedaisy_calls = 0
    end

    # A step that fails three times is not tried again.
    def safe(name, fallback = nil)
      return fallback if @failures[name] >= 3
      yield
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      @failures[name] += 1
      note(name, e)
      fallback
    end

    def tick
      @frames += 1
      return if @frames % 10 != 0
      t = now
      timed(:hook_battle) { hook_battle } if @frames % 200 == 0 || !@battleClass
      timed(:hook_shiny) { hook_shiny } if @frames % 200 == 0 || !@shinyHook
      timed(:hook_text) { hook_text } unless @textHooked
      timed(:hook_entry) { hook_entry } unless @entryHooked
      timed(:hook_zoom) { hook_zoom } unless @zoomHooked
      timed(:pad_setup) { pad_setup } unless @padDone
      timed(:feed_check) { feed_check }
      timed(:commands) { read_commands } if CMD && t - (@cmdAt || 0) >= 0.25 && (@cmdAt = t)
      timed(:zoom) { apply_zoom }
      timed(:autosave) { PokeDaisyAutosave.tick } if defined?(PokeDaisyAutosave) && PokeDaisyAutosave::ON
      if @bookWanted
        @bookWanted = false
        book_tick(t, true)
      end
      interval = @slow > 3 ? 2.0 : 0.5
      return if t - @last < interval
      @last = t
      timed(:dump) { dump }
      book_tick(t)
      took = now - t
      @slow = took > 0.03 ? @slow + 1 : [@slow - 1, 0].max
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      note(:tick, e)
    end

    # ---- the battle: the class is defined after this file runs, so it's hooked once it exists ----
    # Looked at again every few seconds for the whole play: a game that loads its scripts from files of its own (or a
    # plugin) can define pbStartBattle after the class first shows up, or define it again over PokeDaisy's wrapper,
    # and then the battle was never seen (the wings showed no foe). Each time the game's definition isn't the
    # wrapper any more, the newest one is wrapped (under an alias of its own, so an older wrapper still calls the
    # definition it wrapped).
    def hook_battle
      @hookTries += 1
      klass = nil
      klass = ::Battle if defined?(::Battle) && ::Battle.is_a?(Class)
      klass ||= ::PokeBattle_Battle if defined?(::PokeBattle_Battle) && ::PokeBattle_Battle.is_a?(Class)
      return unless klass
      @battleWraps ||= {}
      @battleWraps.clear if @battleClass != klass
      @battleClass = klass
      [:initialize, :pbStartBattle].each do |name|
        next unless klass.method_defined?(name) || klass.private_method_defined?(name)
        cur = (klass.instance_method(name) rescue nil)
        next if cur && @battleWraps[name] && cur == @battleWraps[name]
        battle_wrap(klass, name)
        @battleWraps[name] = (klass.instance_method(name) rescue nil)
      end
    rescue Exception => e
      note(:hook_battle, e)
    end

    def battle_wrap(klass, name)
      @battleWrapN = (@battleWrapN || 0) + 1
      orig = :"pokedaisy_battle_#{name}_#{@battleWrapN}"
      klass.send(:alias_method, orig, name)
      if name == :initialize
        klass.send(:define_method, name) do |*args|
          r = send(orig, *args)
          PokeDaisyCompanion.battle = self
          r
        end
        klass.send(:private, name)
      else
        # The whole battle runs inside pbStartBattle: its end is the battle's (some games never set in_battle).
        klass.send(:define_method, name) do |*args|
          begin
            PokeDaisyCompanion.unzoom
            PokeDaisyCompanion.battle = self
            PokeDaisyCompanion.fighting = true
            send(orig, *args)
          ensure
            PokeDaisyCompanion.fighting = false
            PokeDaisyCompanion.battle = nil
          end
        end
      end
      klass.send(:ruby2_keywords, name) if klass.respond_to?(:ruby2_keywords, true)
      log_line("battle: #{klass} #{name} wrapped#{@battleWrapN > 2 ? ' again (the game defined it anew)' : ''}")
    end

    # A game's method wrapped: HOOK gets the object, the arguments and the original to call. The old way (an alias)
    # so Ruby 1.8 players (an older mkxp) work as well as Ruby 3 ones.
    def chain(klass, name, &hook)
      orig = :"pokedaisy_#{name.to_s.sub('=', '_set')}"
      return false if klass.method_defined?(orig) || klass.private_method_defined?(orig)
      return false unless klass.method_defined?(name) || klass.private_method_defined?(name)
      klass.send(:alias_method, orig, name)
      klass.send(:define_method, name) do |*args|
        me = self
        hook.call(me, args, lambda { |*a| me.send(orig, *a) })
      end
      klass.send(:ruby2_keywords, name) if klass.respond_to?(:ruby2_keywords, true)
      true
    end

    # SHINY ODDS (POKEDAISY_PC_CMD's shiny=<N>, 0 = the game's own): a wild Pokemon the game has just made, not shiny by
    # itself, is made shiny so one in about N is. Through the game's own hook for a new wild one (v20+'s
    # EventHandlers :on_wild_pokemon_created, v15 to v19's Events.onWildPokemonCreate), which runs after the game's own
    # shiny roll and Shiny Charm and before the battle shows it; a game with neither gets pbGenerateWildPokemon wrapped
    # (looked at again like the battle's, in case the game defines it anew). Trainers' Pokemon, gifts, eggs and trades
    # never pass there. Made shiny by the game's own flag (shiny= from v18, makeShiny before), so its nature, gender,
    # ability, IVs and moves stay as the game rolled them. No game file is changed.
    attr_reader :shinyOdds, :shinyMade

    def hook_shiny
      if @shinyHook.nil?
        if defined?(::EventHandlers) && ::EventHandlers.respond_to?(:add)
          ::EventHandlers.add(:on_wild_pokemon_created, :pokedaisy_shiny_odds, proc { |pk| PokeDaisyCompanion.shiny_roll(pk) })
          @shinyHook = :handlers
        elsif defined?(::Events) && ::Events.respond_to?(:onWildPokemonCreate) && ::Events.respond_to?(:onWildPokemonCreate=)
          ::Events.onWildPokemonCreate += proc { |_sender, e| PokeDaisyCompanion.shiny_roll(e.is_a?(Array) ? e[0] : e) }
          @shinyHook = :events
        end
        log_line("shiny: #{@shinyHook} hooked") if @shinyHook
      end
      return if @shinyHook && @shinyHook != :wrap
      return unless Object.private_method_defined?(:pbGenerateWildPokemon) || Object.method_defined?(:pbGenerateWildPokemon)
      cur = (Object.instance_method(:pbGenerateWildPokemon) rescue nil)
      return if cur && @shinyWrap && cur == @shinyWrap
      @shinyWrapN = (@shinyWrapN || 0) + 1
      orig = :"pokedaisy_wild_#{@shinyWrapN}"
      Object.send(:alias_method, orig, :pbGenerateWildPokemon)
      Object.send(:define_method, :pbGenerateWildPokemon) do |*args|
        pk = send(orig, *args)
        PokeDaisyCompanion.shiny_roll(pk)
        pk
      end
      Object.send(:private, :pbGenerateWildPokemon)
      @shinyWrap = (Object.instance_method(:pbGenerateWildPokemon) rescue nil)
      @shinyHook = :wrap
      log_line("shiny: pbGenerateWildPokemon wrapped#{@shinyWrapN > 1 ? ' again' : ''}")
    rescue Exception => e
      note(:hook_shiny, e)
    end

    # The game's own odds, out of 65536 (v19+'s Settings::SHINY_POKEMON_CHANCE, older SHINYPOKEMONCHANCE; 8 if neither).
    def shiny_base
      n = nil
      n = ::Settings::SHINY_POKEMON_CHANCE if defined?(::Settings::SHINY_POKEMON_CHANCE)
      n ||= ::SHINYPOKEMONCHANCE if defined?(::SHINYPOKEMONCHANCE)
      n.is_a?(Numeric) && n > 0 ? n : 8
    rescue StandardError
      8
    end

    # The chance one that isn't shiny by itself is made shiny, so one in [odds] is (0 when the game's are as good).
    def shiny_chance(odds, base)
      return 0.0 if odds.nil? || odds <= 0
      b = base / 65536.0
      c = (1.0 / odds - b) / (1.0 - b)
      c < 0 ? 0.0 : c > 1 ? 1.0 : c
    end

    def shiny_roll(pk)
      return false if pk.nil? || @shinyOdds.to_i <= 0 || egg?(pk) || shiny?(pk)
      return false unless rand < shiny_chance(@shinyOdds, shiny_base)
      if pk.respond_to?(:shiny=) then pk.shiny = true
      elsif pk.respond_to?(:makeShiny) then pk.makeShiny
      else return false
      end
      made = shiny?(pk)
      @shinyMade = (@shinyMade || 0) + 1 if made
      log_line("shiny: wild one made shiny (1 in #{@shinyOdds})") if made
      made
    rescue Exception => e
      note(:shiny_roll, e)
      false
    end

    # THE CONTROLLER. A game on mkxp-z's own Input reads the controller itself (PAD native). Older Essentials games
    # replace that Input with one that asks Windows for the keyboard's keys (GetAsyncKeyState), so a controller does
    # nothing there (PAD keys): PokeDaisy presses the game's own keys for the controller's buttons, the first key the
    # game ties to each of its buttons (PAD_KEYS). Either way PAD_ROLES says what the game does with its buttons (its
    # map scene and its player read for the menu, run and the registered item keys), for the controls under the
    # picture.
    PAD_BUTTONS = %w[C B A X Y Z L R F5 UP DOWN LEFT RIGHT]

    def pad_setup
      @padDone = true
      win32 = Input.respond_to?(:getstate) && Input.respond_to?(:buttonToKey)
      @padMode = win32 ? 'keys' : 'native'
      if win32
        keys = []
        PAD_BUTTONS.each do |b|
          next unless Input.const_defined?(b)
          vk = ((Input.buttonToKey(Input.const_get(b)) rescue nil) || [])[0]
          keys << "#{b}:#{vk}" if vk.is_a?(Integer) && vk > 0 && vk < 256
        end
        @padKeys = keys.join(',')
      end
      # LEAN: the roles come from reading every one of the game's scripts (thousands of files in Reborn and
      # Rejuvenation): read again only when the game's button numbers changed, not each time it redefines Input.
      sig = PAD_BUTTONS.map { |b| (Input.const_get(b) rescue nil) }
      if !LEAN || sig != @rolesSig || !@padRoles
        @rolesSig = sig
        @padRoles = timed(:pad_roles) { pad_roles }
      end
      feed_setup # every game: no key is pressed for the controller (keys mode too)
    rescue Exception => e
      note(:pad, e)
    end

    # PAD FEED. On mkxp-z PokeDaisy hides the controller from the game's player and used to press its keys instead,
    # which reach the game only while its window has the foreground, and only as the player's key bindings (F1) say.
    # So PokeDaisy writes the game's buttons held to POKEDAISY_PC_PAD ("m<mask>;", a bit for each of PAD_BUTTONS),
    # and Input answers from it too: read at each Input.update, so press?, trigger?, repeat? and release? keep RGSS's
    # own frame by frame meaning, and dir4 and dir8 follow the pad's directions. The game's own reading (the keyboard)
    # still works alongside. PokeDaisy stops pressing keys once the JSON says pad_feed.
    PAD = ENV['POKEDAISY_PC_PAD']

    def feed_setup
      # native: the game's player reads the pad itself, except a game reading only the keyboard, which can't.
      return if @feedOn || !PAD || !File.exist?(PAD) || (INPUT_PATH == 'native' && @padMode != 'keys')
      @feedNow = @feedPrev = 0
      @feedHeld = Array.new(PAD_BUTTONS.size, 0)
      @feedMine = {}
      @feedGen = 0
      @q = [0, 0, 0, 0] # lean: the buttons pressed, triggered, repeating and released at the last Input.update
      @repAt = Array.new(PAD_BUTTONS.size, 0.0)
      @vkHeld = Array.new(256, false)
      $pokedaisy_vk = nil
      @feedStyle = feed_style
      @feedOn = feed_wrap
    rescue Exception => e
      note(:feed, e)
    end

    # How the pad reaches this game. 'feed': every one of Input's answers (press?, trigger?...) wrapped and answered
    # from the pad, edges per Input.update, repeat counted in updates (every game but the four). 'source' and the
    # game's own keyboard Input (old Essentials: Input.getstate asks Windows for a key): getstate says the pad's keys
    # are down, and the game's own update, trigger?, repeat?, dir4... do the rest at their own cost and timing, as
    # with the keyboard (:source). 'source' on mkxp-z's own Input: the answers are still wrapped, but each is one bit
    # test of edges worked out once per Input.update, and repeat? goes by the clock, 0.4 s then every 0.1 s, however
    # often the game runs Input.update (:lean).
    def feed_style
      return :calls if INPUT_PATH == 'feed'
      return :source if @feedStyle != :lean_fallback && Input.respond_to?(:getstate) && Input.respond_to?(:buttonToKey)
      :lean
    end

    FEED_METHODS = [:update, :press?, :trigger?, :repeat?, :release?, :dir4, :dir8]
    SOURCE_METHODS = [:update, :getstate]
    LEAN_ASK = { :press? => 0, :trigger? => 1, :repeat? => 2, :release? => 3 }

    # Wraps each of Input's methods that isn't PokeDaisy's wrapper now. Run again every few frames (feed_check): a game
    # whose scripts define Input afresh after its first screens (Awakening's own keyboard Input comes after its
    # language choice) replaces the wrappers, and the controller stopped there. Its button numbers (Input::C...) may
    # change with it, so they're read again too. Ruby 1.8 as well (XP games on a borrowed player): no singleton_class,
    # no %i[], no File.binread.
    def feed_wrap
      bits = {}
      PAD_BUTTONS.each_with_index do |b, i|
        next unless Input.const_defined?(b)
        bits[Input.const_get(b)] = i
        bits[b.to_sym] = i
      end
      return false if bits.empty?
      @feedBit = bits
      source_keys if @feedStyle == :source
      sc = (class << Input; self; end)
      changed = false
      (@feedStyle == :source ? SOURCE_METHODS : FEED_METHODS).each do |m|
        next unless sc.method_defined?(m)
        cur = sc.instance_method(m)
        next if @feedMine[m] && @feedMine[m] == cur
        @feedGen += 1
        orig = :"pokedaisy_feed_#{@feedGen}"
        sc.send(:alias_method, orig, m)
        style = @feedStyle
        if m == :update && style == :source
          # The pad first, then the game's own update reads its keys (getstate) with the pad's among them.
          sc.send(:define_method, m) do |*a|
            $pokedaisy_updates += 1 if PokeDaisyCompanion.feed_depth(1) == 1
            begin
              PokeDaisyCompanion.feed_read if PokeDaisyCompanion.feed_outer?
              $pokedaisy_asked = false
              r = send(orig, *a)
              PokeDaisyCompanion.source_check if PokeDaisyCompanion.feed_outer?
            ensure
              PokeDaisyCompanion.feed_depth(-1)
            end
            r
          end
        elsif m == :update
          sc.send(:define_method, m) do |*a|
            $pokedaisy_updates += 1 if PokeDaisyCompanion.feed_depth(1) == 1
            begin
              r = send(orig, *a)
            ensure
              PokeDaisyCompanion.feed_depth(-1)
            end
            PokeDaisyCompanion.feed_read
            r
          end
        elsif m == :getstate
          # Called for each of the 256 keys at every update: globals only, no call into the companion.
          sc.send(:define_method, m) do |*a|
            $pokedaisy_calls += 1
            $pokedaisy_asked = true
            v = $pokedaisy_vk
            (v && a[0].is_a?(Integer) && v[a[0]]) || send(orig, *a)
          end
        elsif m == :dir4 || m == :dir8
          sc.send(:define_method, m) do |*a|
            $pokedaisy_calls += 1
            d = PokeDaisyCompanion.feed_dir(m == :dir8)
            d == 0 ? send(orig, *a) : d
          end
        elsif style == :lean
          k = LEAN_ASK[m]
          sc.send(:define_method, m) do |*a|
            $pokedaisy_calls += 1
            PokeDaisyCompanion.lean?(k, a[0]) || send(orig, *a)
          end
        else
          sc.send(:define_method, m) do |*a|
            $pokedaisy_calls += 1
            PokeDaisyCompanion.feed?(m, a[0]) || send(orig, *a)
          end
        end
        @feedMine[m] = sc.instance_method(m)
        changed = true
      end
      if changed && @feedWrapped
        @padDone = false # the game's Input changed: its mode, keys and roles are read again
        note(:feedwrap, RuntimeError.new("Input redefined, wrapped again"))
      end
      @feedWrapped = true
      true
    end

    def feed_check
      feed_wrap if @feedOn
    rescue Exception => e
      note(:feedcheck, e)
    end

    # Inside a wrapped Input.update: a game's update that calls an earlier one (aliased) reaches two wrappers, and
    # only the outermost reads. The depth after the change.
    def feed_depth(d)
      @feedDepth = (@feedDepth || 0) + d
    end

    def feed_outer?
      @feedDepth == 1
    end

    def feed_read
      # Once for each Input.update the game makes (the outermost wrapper's), as RGSS's own: trigger? is true until the
      # next update. Read once a frame (Graphics.frame_count) instead, a game whose loop runs its Input.update more
      # often than the frame count moves (Indigo, at its own 40 frames a second) saw one press as two or three: the
      # cursor skipped rows.
      return if (@feedDepth || 0) > (@feedStyle == :source ? 1 : 0)
      # One handle for the whole play, read again from its start: opening the file at each read made Windows'
      # antivirus scan it after every press, and the game waited for the scan (lag after each button).
      t = nil
      begin
        @padIO ||= File.open(PAD, 'rb')
        @padIO.seek(0)
        t = @padIO.read(16)
      rescue Exception
        (@padIO.close rescue nil) if @padIO
        @padIO = nil
      end
      m = t =~ /\Am(\d+);/ ? $1.to_i : @feedNow
      @padUsed = true if m != 0 # NAME ENTRY: the player is on the controller
      @feedPrev = @feedNow
      @feedNow = m
      if @feedStyle == :calls
        @feedHeld.each_index { |i| @feedHeld[i] = m[i] == 1 ? @feedHeld[i] + 1 : 0 }
      elsif (m | @feedPrev) != 0 || @q[2] != 0 || @q[3] != 0
        lean_edges(m, @feedPrev)
      end
      source_vks(m) if @feedStyle == :source && m != @vkMask
    rescue Exception => e
      note(:feedread, e)
    end

    # LEAN: the edges, once per Input.update, as bit masks; repeat? by the clock (RGSS's 0.4 s, then every 0.1 s), so a
    # game running Input.update two or three times a frame repeats no faster, and a stall doesn't fire a burst.
    REPEAT_START = 0.4
    REPEAT_STEP = 0.1

    def lean_edges(m, before)
      trig = m & ~before
      rep = trig
      if m != 0
        t = now
        PAD_BUTTONS.size.times do |i|
          next unless m[i] == 1
          @feedHeld[i] += 1
          if trig[i] == 1
            @repAt[i] = t + REPEAT_START
          elsif t >= @repAt[i]
            rep |= 1 << i
            nxt = @repAt[i] + REPEAT_STEP
            @repAt[i] = nxt > t ? nxt : t + REPEAT_STEP
          end
        end
      end
      PAD_BUTTONS.size.times { |i| @feedHeld[i] = 0 if m[i] == 0 }
      @q[0] = m
      @q[1] = trig
      @q[2] = rep
      @q[3] = before & ~m
    end

    def lean?(k, b)
      q = @q[k]
      return false if q == 0
      i = @feedBit[b]
      i ? q[i] == 1 : false
    end

    # SOURCE: the Windows key code the game ties to each of its buttons (its own buttonToKey, the first key), read
    # again with the wrappers; the keys down for the pad's buttons, kept until the pad changes.
    def source_keys
      @vkFor = PAD_BUTTONS.map do |b|
        vk = Input.const_defined?(b) ? (((Input.buttonToKey(Input.const_get(b)) rescue nil) || [])[0]) : nil
        vk.is_a?(Integer) && vk > 0 && vk < 256 ? vk : nil
      end
      @vkMask = nil
    end

    def source_vks(m)
      @vkMask = m
      @vkHeld.fill(false)
      @vkFor.each_with_index { |vk, i| @vkHeld[vk] = true if vk && m[i] == 1 }
      $pokedaisy_vk = m != 0 ? @vkHeld : nil # what getstate's wrapper reads
    end

    # The game's update didn't ask getstate for any key: it reads its keys some other way, so getstate is no source.
    # Back to the lean answers (wrapped again at once), and the log says so. A few updates that skip it (a game pausing
    # its input while its window is behind) are allowed.
    def source_check
      if !$pokedaisy_asked
        @sourceMissed = (@sourceMissed || 0) + 1
        return if @sourceMissed < 40
        @feedStyle = :lean_fallback
        @feedStyle = feed_style
        @feedMine = {}
        $pokedaisy_vk = nil
        note(:source, RuntimeError.new("the game's Input.update never asks getstate: lean answers instead"))
        feed_wrap
      else
        @sourceMissed = 0
      end
    end

    def feed?(m, b)
      return false unless @feedOn && (@feedNow | @feedPrev) != 0
      i = @feedBit[b]
      return false unless i
      now = @feedNow[i] == 1
      before = @feedPrev[i] == 1
      case m
      when :press? then now
      when :trigger? then now && !before
      when :release? then before && !now
      else
        return false unless now
        return true unless before
        # RGSS's repeat: the press, then after about 0.4 s every 0.1 s, at the game's frame rate.
        fr = (Graphics.frame_rate rescue 40).to_i
        fr = 40 if fr <= 0
        start = (fr * 0.4).round
        step = [(fr * 0.1).round, 1].max
        n = @feedHeld[i] - 1
        n >= start && (n - start) % step == 0
      end
    rescue Exception
      false
    end

    def feed_dir(eight)
      return 0 unless @feedOn && @feedNow != 0
      on = lambda { |n| (i = PAD_BUTTONS.index(n)) && @feedNow[i] == 1 }
      v = (on.call('DOWN') ? 1 : 0) - (on.call('UP') ? 1 : 0)
      h = (on.call('RIGHT') ? 1 : 0) - (on.call('LEFT') ? 1 : 0)
      return 0 if v == 0 && h == 0
      return 5 - 3 * v + h if eight
      # dir4: the newest of the two when both are held, as RGSS's own.
      return (v > 0 ? 2 : 8) if h == 0
      return (h > 0 ? 6 : 4) if v == 0
      vi = PAD_BUTTONS.index(v > 0 ? 'DOWN' : 'UP')
      hi = PAD_BUTTONS.index(h > 0 ? 'RIGHT' : 'LEFT')
      @feedHeld[hi] <= @feedHeld[vi] ? (h > 0 ? 6 : 4) : (v > 0 ? 2 : 8)
    rescue Exception
      0
    end

    # The game's scripts' text: its script list, and the folders some games load theirs from.
    def script_texts
      list = []
      ($RGSS_SCRIPTS || []).each do |x|
        t = (Zlib::Inflate.inflate(x[2]) rescue nil)
        list << t if t
      end
      (Dir['Scripts/**/*.rb'] + Dir['Data/Scripts/**/*.rb'] + Dir['Plugins/**/*.rb'])[0, 3000].each do |f|
        t = (File.open(f, 'rb') { |io| io.read } rescue nil)
        list << t if t
      end
      list
    end

    def pad_roles
      letter = {}
      %w[C B A X Y Z L R F5].each do |b|
        v = (Input.const_get(b) rescue nil)
        letter[v] ||= b if v.is_a?(Integer)
      end
      found = {}
      script_texts.each do |t|
        lines = t.split("\n")
        lines.each_with_index do |l, i|
          if !found['MENU'] && l =~ /menu_calling\s*=\s*true|pbCallMenu\b|call_menu\b/
            near = lines[[i - 3, 0].max..i].join(' ')
            found['MENU'] = $1 if near =~ /.*Input\.trigger\?\(\s*Input::(\w+)/
          end
          if !found['ITEMS'] && l =~ /pbUseKeyItem\b|ready_menu|PokemonReadyMenu|keyItemCalling|key_item_calling/
            near = lines[[i - 3, 0].max..i].join(' ')
            found['ITEMS'] = $1 if near =~ /.*Input\.trigger\?\(\s*Input::(\w+)/
          end
          if !found['RUN'] && l =~ /def\s+(pbCanRun\?|can_run\?)\s*$/
            body = (lines[i + 1, 12] || []).join(' ')
            found['RUN'] = $1 if body =~ /Input\.press\?\(\s*Input::(\w+)/
          end
        end
        break if found.size == 3
      end
      roles = { 'C' => ['CONFIRM'], 'B' => ['BACK'] }
      %w[MENU RUN ITEMS].each do |r|
        v = found[r] && (Input.const_get(found[r]) rescue nil)
        b = letter[v]
        (roles[b] ||= []) << r if b
      end
      out = []
      %w[C B A X Y Z L R F5].each { |b| out << "#{b}:#{roles[b].join('/')}" if roles[b] }
      out.join(',')
    rescue Exception => e
      note(:roles, e)
      'C:CONFIRM,B:BACK'
    end

    # INSTANT TEXT: the game's message windows show a whole line at once (Essentials' letter by letter off).
    def hook_text
      @textHooked = true
      return unless defined?(::Window_AdvancedTextPokemon)
      chain(::Window_AdvancedTextPokemon, :letterbyletter=) do |obj, args, orig|
        orig.call(PokeDaisyCompanion.instantText ? false : args[0])
      end
    rescue Exception
      nil
    end

    # NAME ENTRY. A game's keyboard name screen (PokemonEntryScene: typed letters, ENTER to confirm) can't be used
    # from a controller, and a handheld has no keyboard. Once the controller has pressed a button this play, that
    # one entry opens as the game's own letter grid instead, driven by the arrows, C (pick a letter, OK) and B (rub
    # one out): PokemonEntryScene2 where the game has it (Essentials v17 to v21), or the keyboard scene's own grid
    # (USEKEYBOARD off for that entry) in games that dropped the second scene (Reborn, Rejuvenation). The player's
    # saved option is never changed, and a game with neither is left as it is.
    def hook_entry
      @entryTries = (@entryTries || 0) + 1
      @entryHooked = true if @entryTries > 600
      return unless defined?(::PokemonEntry) && ::PokemonEntry.is_a?(Class)
      @entryHooked = true
      chain(::PokemonEntry, :pbStartScreen) do |obj, args, orig|
        PokeDaisyCompanion.entry_grid(obj) { orig.call(*args) }
      end
    rescue Exception => e
      @entryHooked = true
      note(:hook_entry, e)
    end

    attr_accessor :padUsed

    # The keyboard scene of OBJ (a PokemonEntry) swapped for a letter grid while the block runs. Anything
    # unexpected: the game's own entry, untouched.
    def entry_grid(obj)
      how = @padUsed ? safe(:entry_grid, nil) { entry_swap(obj) } : nil
      begin
        yield
      ensure
        entry_restore(obj, how) if how
      end
    end

    def entry_swap(obj)
      return nil unless defined?(::PokemonEntryScene) && ::PokemonEntryScene.is_a?(Class)
      scene = obj.instance_variable_get(:@scene)
      return nil unless scene.is_a?(::PokemonEntryScene)
      two = defined?(::PokemonEntryScene2) && ::PokemonEntryScene2.is_a?(Class) ? ::PokemonEntryScene2 : nil
      return nil if two && scene.is_a?(two)
      if two && [:pbStartScene, :pbEntry, :pbEndScene].all? { |m| two.method_defined?(m) }
        obj.instance_variable_set(:@scene, two.new)
        log_line('name entry: the letter grid (PokemonEntryScene2) for the controller')
        return [:scene, scene]
      end
      k = scene.class.ancestors.find { |a| a.is_a?(Class) && a <= ::PokemonEntryScene && own_const?(a, :USEKEYBOARD) }
      return nil unless k && k.const_get(:USEKEYBOARD) == true && scene.respond_to?(:pbEntry2)
      k.send(:remove_const, :USEKEYBOARD)
      k.const_set(:USEKEYBOARD, false)
      log_line('name entry: the letter grid (USEKEYBOARD off) for the controller')
      [:const, k]
    end

    # KLASS's own constant, not one it inherits (Ruby 1.8's const_defined? takes no second argument).
    def own_const?(klass, name)
      klass.const_defined?(name, false)
    rescue ArgumentError
      klass.const_defined?(name)
    end

    def entry_restore(obj, how)
      if how[0] == :scene
        obj.instance_variable_set(:@scene, how[1])
      else
        k = how[1]
        k.send(:remove_const, :USEKEYBOARD) if own_const?(k, :USEKEYBOARD)
        k.const_set(:USEKEYBOARD, true)
      end
    rescue Exception => e
      note(:entry_restore, e)
    end

    def in_battle?
      return true if @fighting
      $game_temp && $game_temp.respond_to?(:in_battle) && $game_temp.in_battle
    end

    # ---- names ----
    def species_name(sp, form = 0)
      safe(:sname, sp.to_s) do
        if defined?(GameData::Species) && GameData::Species.respond_to?(:get)
          if form && form != 0 && GameData::Species.respond_to?(:get_species_form)
            GameData::Species.get_species_form(sp, form).name
          else
            GameData::Species.get(sp).name
          end
        elsif respond_to_global?(:getMonName)
          (Object.instance_method(:getMonName).arity == 1 rescue false) ? getMonName(sp) : getMonName(sp, form || 0)
        elsif defined?(PBSpecies) && PBSpecies.respond_to?(:getName)
          PBSpecies.getName(sp)
        else
          sp.to_s
        end
      end
    end

    def respond_to_global?(name)
      Object.private_method_defined?(name) || Object.method_defined?(name)
    end

    # A type as its English id in capitals ("FIRE"): a symbol is that already; an old game's number goes through
    # its PBTypes names.
    def type_id(t)
      return nil if t.nil?
      return t.to_s.upcase if t.is_a?(Symbol) || t.is_a?(String)
      if t.is_a?(Integer)
        # The type's constant ("FIRE") first: getName is in the game's language ("FUEGO" in a Spanish game).
        if defined?(PBTypes) && PBTypes.is_a?(Module)
          @typeNames ||= begin
            h = {}
            PBTypes.constants.each do |c|
              v = (PBTypes.const_get(c) rescue nil)
              h[v] ||= c.to_s.upcase if v.is_a?(Integer) && c.to_s =~ /\A[A-Z]+\z/
            end
            h
          end
          names = @typeNames
          @typeNames = nil if names.empty?
          return names[t] if names[t]
        end
        if defined?(PBTypes) && PBTypes.respond_to?(:getName)
          n = PBTypes.getName(t)
          return n.to_s.upcase if n
        end
        if defined?(GameData::Type)
          return GameData::Type.get(t).id.to_s.upcase
        end
      end
      return t.id.to_s.upcase if t.class.name.to_s =~ /GameData/ && t.respond_to?(:id)
      t.to_s.upcase
    end

    def mon_types(m)
      ts = safe(:mtypes, []) do
        if m.respond_to?(:types)
          m.types
        elsif m.respond_to?(:pbTypes)
          m.pbTypes(true)
        elsif m.respond_to?(:type1)
          [m.type1, m.type2]
        else
          []
        end
      end
      (ts || []).compact.map { |t| type_id(t) }.compact.uniq[0, 2]
    end

    def item_name(it)
      return nil if it.nil? || it == 0 || it == :NONE
      safe(:iname, it.to_s) do
        if defined?(GameData::Item) && GameData::Item.respond_to?(:get)
          GameData::Item.get(it).name
        elsif respond_to_global?(:getItemName)
          getItemName(it)
        elsif defined?(PBItems) && PBItems.respond_to?(:getName)
          PBItems.getName(it)
        else
          it.to_s
        end
      end
    end

    STATUS = { 1 => 'SLP', 2 => 'PSN', 3 => 'BRN', 4 => 'PAR', 5 => 'FRZ',
               :SLEEP => 'SLP', :POISON => 'PSN', :BURN => 'BRN', :PARALYSIS => 'PAR', :FROZEN => 'FRZ' }.freeze

    def status_of(m)
      s = safe(:status) { m.status }
      STATUS[s] || ''
    end

    def egg?(m)
      safe(:egg, false) do
        if m.respond_to?(:egg?) then m.egg?
        elsif m.respond_to?(:isEgg?) then m.isEgg?
        else false
        end
      end
    end

    def shiny?(m)
      safe(:shiny, false) do
        if m.respond_to?(:shiny?) then m.shiny?
        elsif m.respond_to?(:isShiny?) then m.isShiny?
        else false
        end
      end
    end

    # The party icon's file, relative to the game's folder: the game's own answer where it has one, else the usual
    # places by the species' id (Reborn keeps Graphics/Icons/<species>.png, v19+ Graphics/Pokemon/Icons/<ID>.png).
    def icon_of(m)
      return icon_now(m) unless LEAN
      # LEAN: the game's own answer asked once for each look (an old game resolves a dozen file names for it).
      key = [safe(:species) { m.species }, form_of(m), egg?(m), shiny?(m), safe(:gender, 0) { m.gender }]
      @iconOf ||= {}
      @iconOf.clear if @iconOf.size > 400
      return @iconOf[key] if @iconOf.key?(key)
      @iconOf[key] = icon_now(m)
    end

    def icon_now(m)
      f = safe(:icon, nil) do
        g = nil
        if defined?(GameData::Species) && GameData::Species.respond_to?(:icon_filename_from_pokemon)
          g = GameData::Species.icon_filename_from_pokemon(m)
        elsif respond_to_global?(:pbPokemonIconFile)
          g = pbPokemonIconFile(m)
        end
        g.is_a?(String) ? g : nil
      end
      f = with_png(f) if f
      return f if f
      sp = safe(:species) { m.species }
      return nil if sp.nil?
      egg = egg?(m)
      @iconCache ||= {}
      key = [sp, egg]
      return @iconCache[key] if @iconCache.key?(key)
      id = sp.is_a?(Integer) ? format('%03d', sp) : sp.to_s
      names = egg ? ["#{id.downcase}egg", "icon#{id}egg", 'iconEgg', 'Egg'] : [id.downcase, "icon#{id}", id]
      dirs = ['Graphics/Icons', 'Graphics/Pokemon/Icons', 'Graphics/Pictures/Icons']
      found = nil
      dirs.each do |d|
        names.each do |n|
          c = "#{d}/#{n}.png"
          (found = c; break) if File.exist?(c)
        end
        break if found
      end
      @iconCache[key] = found
    end

    def with_png(f)
      return f if f =~ /\.(png|gif|bmp)\z/i && File.exist?(f)
      %w[.png .gif .bmp].each { |e| return f + e if File.exist?(f + e) }
      nil
    end

    def form_of(m)
      safe(:form, 0) { m.respond_to?(:form) ? (m.form || 0) : 0 }
    end

    def mon(m)
      return nil unless m
      egg = egg?(m)
      sp = safe(:species) { m.species }
      h = {
        'species' => egg ? 'Egg' : species_name(sp, form_of(m)),
        'id' => sp.to_s,
        'form' => form_of(m),
        'name' => safe(:name, '') { m.name.to_s },
        'level' => safe(:level, 0) { m.level.to_i },
        'hp' => safe(:hp, 0) { m.hp.to_i },
        'maxhp' => safe(:totalhp, 0) { m.totalhp.to_i },
        'status' => status_of(m),
        'egg' => egg,
        'shiny' => shiny?(m)
      }
      h['types'] = egg ? [] : mon_types(m)
      it = safe(:item) { m.respond_to?(:item_id) ? m.item_id : m.item }
      h['item'] = item_name(it) || ''
      h['icon'] = icon_of(m) || ''
      h
    end

    # SAVE SLOTS: the file the game saves to now (PokeDaisy keeps its other slots beside it). Asked again every few
    # seconds: a game with save slots of its own picks one on its load screen. The ways the fan games name it:
    # - a "Multi Save" plugin (Indigo's "Partida N", Floral Tempus's "File A"): SaveData.get_full_path($player.save_slot)
    # - Reborn's family (Rejuvenation, Desolation): RTP.getSaveSlotPath($Unidata[:saveslot]), Game_N.rxdata
    # - a slot in the game's own state (GS Vitro): $PokemonGlobal.saveSlot, Game_N.rxdata past slot 1
    # - plugins that rewrite SaveData::FILE_PATH (Fire Ash's "Save Files/GameN", Tectonic's "Save Game/GameN"),
    #   relative to the game's folder, and plain v19+ games: SaveData::FILE_PATH as it stands now
    # - older Essentials: RTP.getSaveFileName('Game.rxdata')
    def save_file
      t = now
      return @saveFile if @saveFileAt && t - @saveFileAt < 5.0
      @saveFileAt = t
      @saveFile = safe(:savefile, @saveFile) do
        f = slot_save_file
        if f.nil? && defined?(SaveData) && SaveData.const_defined?(:FILE_PATH)
          f = SaveData::FILE_PATH
        elsif f.nil? && defined?(RTP) && RTP.respond_to?(:getSaveFileName)
          f = RTP.getSaveFileName('Game.rxdata')
        end
        f ? File.expand_path(f.to_s) : nil
      end
    end

    def slot_save_file
      if defined?(SaveData) && SaveData.respond_to?(:get_full_path)
        p = player
        slot = p && p.respond_to?(:save_slot) ? p.save_slot : nil
        slot = SaveData.get_newest_save_slot if slot.nil? && SaveData.respond_to?(:get_newest_save_slot)
        return SaveData.get_full_path(slot) if slot
      end
      if defined?(RTP) && RTP.respond_to?(:getSaveSlotPath) && defined?($Unidata) && $Unidata.is_a?(Hash)
        return RTP.getSaveSlotPath(($Unidata[:saveslot] || 1).to_i)
      end
      if defined?($PokemonGlobal) && $PokemonGlobal && $PokemonGlobal.respond_to?(:saveSlot) &&
         defined?(RTP) && RTP.respond_to?(:getSaveFileName)
        n = $PokemonGlobal.saveSlot.to_i
        return RTP.getSaveFileName(n > 1 ? "Game_#{n}.rxdata" : 'Game.rxdata')
      end
      nil
    end

    # ---- the player ----
    def player
      return $player if defined?($player) && $player
      return $Trainer if defined?($Trainer) && $Trainer
      nil
    end

    def badges(p)
      safe(:badges, 0) do
        if p.respond_to?(:badge_count) then p.badge_count
        elsif p.respond_to?(:numbadges) then p.numbadges
        elsif p.respond_to?(:badges) then p.badges.count { |b| b }
        else 0
        end
      end
    end

    def play_seconds
      safe(:time, 0) do
        if defined?($stats) && $stats && $stats.respond_to?(:play_time)
          $stats.play_time.to_i
        else
          (Graphics.frame_count / [Graphics.frame_rate, 1].max).to_i
        end
      end
    end

    def map_name(id)
      return @mapName if LEAN && @mapNameId == id && @mapName # LEAN: once a map
      @mapNameId = id
      @mapName = map_name_now(id)
    end

    def map_name_now(id)
      safe(:mapname, '') do
        here = here_name(id)
        if here
          here
        elsif respond_to_global?(:pbGetMapNameFromId)
          begin
            pbGetMapNameFromId(id).to_s
          rescue StandardError
            # Older games put the player's name into the map name, and fail while the player has none yet (a new
            # game's intro). Counted as failures, that turned map names off for the rest of the session.
            respond_to_global?(:pbGetBasicMapNameFromId) ? pbGetBasicMapNameFromId(id).to_s : ''
          end
        elsif $game_map.respond_to?(:name)
          $game_map.name.to_s
        else
          ''
        end
      end
    end

    # The game's own name for the map the player is on. Older games translate it only there
    # (pbGetMessage(MessageTypes::MapNames, ...) in Game_Map#name), while pbGetMapNameFromId gives the map's name as
    # made, so a game played in English showed its maps' Spanish names. nil when there's none to give.
    def here_name(id)
      return nil unless $game_map && $game_map.respond_to?(:map_id) && $game_map.map_id == id
      return nil unless ::Game_Map.method_defined?(:name)
      n = $game_map.name.to_s
      n.empty? ? nil : n
    rescue StandardError
      nil
    end

    # ---- the wild Pokemon here: whatever shape the game keeps them in, as [species, min, max] ----
    def encounters(id)
      return @encList if @encMap == id
      @encMap = id
      @encList = safe(:enc, []) { read_encounters(id) } || []
    end

    def read_encounters(id)
      rows = []
      add = lambda do |sp, lo, hi|
        next if sp.nil? || sp == 0
        rows << [sp, lo.to_i, (hi || lo).to_i]
      end
      if defined?(GameData::Encounter) && GameData::Encounter.respond_to?(:get)
        ver = ($PokemonGlobal.respond_to?(:encounter_version) ? $PokemonGlobal.encounter_version : 0) rescue 0
        e = GameData::Encounter.get(id, ver) rescue nil
        e ||= GameData::Encounter.get(id, 0) rescue nil
        if e && e.respond_to?(:types)
          e.types.each_value { |list| list.each { |s| add.call(s[1], s[2], s[3]) } }
        end
      elsif defined?($PokemonEncounters) && $PokemonEncounters
        types = $PokemonEncounters.instance_variable_get(:@enctypes) || []
        types.each do |list|
          next unless list
          if list.is_a?(Hash) # Reborn: species => [[chance, min, max], ...]
            list.each { |sp, xs| Array(xs).each { |x| add.call(sp, x[1], x[2]) } }
          else
            list.each { |x| add.call(x[0], x[1], x[2]) if x.is_a?(Array) }
          end
        end
      end
      seen = {}
      rows.each do |sp, lo, hi|
        k = sp.to_s
        if seen[k]
          seen[k][2] = [seen[k][2], lo].min
          seen[k][3] = [seen[k][3], hi].max
        else
          seen[k] = [sp, species_name(sp), lo, hi]
        end
      end
      seen.values[0, 16].map do |sp, name, lo, hi|
        { 'species' => name, 'id' => sp.to_s, 'min' => lo, 'max' => hi, 'types' => species_types(sp) }
      end
    end

    def species_types(sp)
      safe(:stypes, []) do
        if defined?(GameData::Species) && GameData::Species.respond_to?(:get)
          d = GameData::Species.get(sp)
          ts = d.respond_to?(:types) ? d.types : [d.type1, d.type2]
          ts.compact.map { |t| type_id(t) }.uniq[0, 2]
        elsif defined?($cache) && $cache.respond_to?(:pkmn) && $cache.pkmn[sp]
          d = $cache.pkmn[sp]
          # Reborn style: a wrapper of forms; form 0's data has the types.
          d = d[0] if !d.respond_to?(:Type1) && d.respond_to?(:[])
          [d.respond_to?(:Type1) ? d.Type1 : nil, d.respond_to?(:Type2) ? d.Type2 : nil].compact.map { |t| type_id(t) }.uniq
        elsif respond_to_global?(:pbGetSpeciesData) && defined?(SpeciesType1)
          [pbGetSpeciesData(sp, 0, SpeciesType1), pbGetSpeciesData(sp, 0, SpeciesType2)].compact.map { |t| type_id(t) }.uniq
        else
          []
        end
      end
    end

    # The dex's seen and caught counts: v19+ $player.pokedex, older games' pokedexSeen / pokedexOwned. Counting walks
    # every species (40 to 80 ms in Fire Ash, the whole cost of its dump), so it's counted again only when the dex's
    # own lists grow (a new species seen or caught shows at the next dump), else once every DEX_EVERY seconds; a game
    # without those lists recounts every DEX_GUESS seconds.
    DEX_EVERY = 30.0
    DEX_GUESS = 3.0

    def dex_counts(p)
      key = dex_key(p)
      t = now
      if @dexAt && @dexPlayer.equal?(p) && key == @dexKey && t - @dexAt < (key ? DEX_EVERY : DEX_GUESS)
        return @dexCounts
      end
      @dexAt = t
      @dexPlayer = p
      @dexKey = key
      @dexCounts = dex_counts_now(p)
    end

    # v19+: the sizes of the dex's seen and owned lists, which grow with each new species (cheap to read).
    def dex_key(p)
      return nil unless p.respond_to?(:pokedex)
      d = p.pokedex
      s = d.instance_variable_get(:@seen)
      o = d.instance_variable_get(:@owned)
      s.respond_to?(:size) && o.respond_to?(:size) ? [d.object_id, s.size, o.size] : nil
    rescue StandardError
      nil
    end

    def dex_counts_now(p)
      safe(:dex, nil) do
        if p.respond_to?(:pokedex) && p.pokedex.respond_to?(:owned_count)
          [p.pokedex.seen_count, p.pokedex.owned_count]
        elsif p.respond_to?(:pokedexOwned)
          [p.pokedexSeen, p.pokedexOwned]
        end
      end
    end

    # ---- the battle's foes ----
    def foes
      b = @battle
      return [] unless b
      list = safe(:battlers, []) { b.respond_to?(:battlers) ? b.battlers : b.instance_variable_get(:@battlers) } || []
      out = []
      list.each_with_index do |bt, i|
        next unless bt && i.odd?
        next if safe(:fainted, false) { bt.respond_to?(:fainted?) ? bt.fainted? : bt.isFainted? }
        sp = safe(:bspecies) { bt.species }
        next if sp.nil? || sp == 0
        h = {
          'species' => species_name(sp, safe(:bform, 0) { bt.form || 0 }),
          'id' => sp.to_s,
          'level' => safe(:blevel, 0) { bt.level.to_i },
          'hp' => safe(:bhp, 0) { bt.hp.to_i },
          'maxhp' => safe(:btotal, 0) { bt.totalhp.to_i },
          'status' => status_of(bt),
          'types' => mon_types(bt)
        }
        pk = safe(:bpoke) { bt.pokemon }
        h['icon'] = pk ? (icon_of(pk) || '') : ''
        out << h
      end
      out
    end

    def foe_team
      b = @battle
      return nil unless b
      safe(:foeteam, nil) do
        party = b.respond_to?(:pbParty) ? b.pbParty(1) : b.instance_variable_get(:@party2)
        trainer = b.respond_to?(:trainerBattle?) ? b.trainerBattle? : (b.respond_to?(:opponent) && b.opponent)
        next nil unless trainer && party
        alive = party.count { |m| m && !egg?(m) && m.hp.to_i > 0 }
        { 'count' => party.compact.size, 'alive' => alive }
      end
    end

    # ---- the player's Pokemon in the battle, with its moves (the Android app's battle card tags each move STRONG,
    # WEAK or NO EFFECT against the foe; the desktop's wings don't use it) ----
    def mine
      b = @battle
      return nil unless b
      list = safe(:battlers, []) { b.respond_to?(:battlers) ? b.battlers : b.instance_variable_get(:@battlers) } || []
      bt = list[0]
      return nil unless bt
      sp = safe(:bspecies) { bt.species }
      return nil if sp.nil? || sp == 0
      h = {
        'species' => species_name(sp, safe(:bform, 0) { bt.form || 0 }),
        'id' => sp.to_s,
        'level' => safe(:blevel, 0) { bt.level.to_i },
        'hp' => safe(:bhp, 0) { bt.hp.to_i },
        'maxhp' => safe(:btotal, 0) { bt.totalhp.to_i },
        'status' => status_of(bt),
        'types' => mon_types(bt)
      }
      moves = safe(:bmoves, []) { bt.respond_to?(:moves) ? bt.moves : [] } || []
      h['moves'] = moves.compact.map { |mv| move_row(mv) }.compact[0, 4]
      h
    end

    MOVE_CATS = { 0 => 'PHYSICAL', 1 => 'SPECIAL', 2 => 'STATUS' }.freeze

    # A move as {name, type, power, cat, pp, maxpp}: v19+ (Battle::Move, Pokemon::Move), older PokeBattle_Move and
    # PBMove, Reborn's own; nil for an empty slot.
    def move_row(mv)
      id = safe(:mvid) { mv.respond_to?(:id) ? mv.id : nil }
      return nil if id.nil? || id == 0 || id == :NONE
      name = safe(:mvname, id.to_s) { mv.respond_to?(:name) && mv.name ? mv.name.to_s : move_name(id) }
      type = safe(:mvtype) { mv.respond_to?(:type) ? mv.type : nil }
      power = safe(:mvpower, 0) do
        k = [:power, :baseDamage, :basedamage, :base_damage].find { |m| mv.respond_to?(m) }
        k ? mv.send(k).to_i : 0
      end
      row = { 'name' => name, 'type' => (type_id(type) || ''), 'power' => power, 'cat' => move_cat(mv) }
      pp = safe(:mvpp) { mv.respond_to?(:pp) ? mv.pp : nil }
      total = safe(:mvtotal) do
        k = [:total_pp, :totalpp, :totalPP].find { |m| mv.respond_to?(m) }
        k ? mv.send(k) : nil
      end
      row['pp'] = pp.to_i if pp
      row['maxpp'] = total.to_i if total
      row
    end

    def move_cat(mv)
      safe(:mvcat, '') do
        if mv.respond_to?(:statusMove?)
          mv.statusMove? ? 'STATUS' : (mv.respond_to?(:physicalMove?) && mv.physicalMove? ? 'PHYSICAL' : 'SPECIAL')
        elsif mv.respond_to?(:pbIsStatus?)
          mv.pbIsStatus? ? 'STATUS' : (mv.respond_to?(:pbIsPhysical?) && mv.pbIsPhysical?(mv.type) ? 'PHYSICAL' : 'SPECIAL')
        elsif mv.respond_to?(:category)
          c = mv.category
          c.is_a?(Integer) ? (MOVE_CATS[c] || '') : c.to_s.upcase
        else
          ''
        end
      end
    end

    def move_name(id)
      if defined?(GameData::Move) && GameData::Move.respond_to?(:get)
        GameData::Move.get(id).name
      elsif respond_to_global?(:getMoveName)
        getMoveName(id)
      elsif defined?(PBMoves) && PBMoves.respond_to?(:getName)
        PBMoves.getName(id)
      else
        id.to_s
      end
    end

    # ---- PokeDaisy's asks: a small file of key=value lines ----
    def read_commands
      st = File.mtime(CMD) rescue nil
      return if st.nil? || st == @cmdStamp
      @cmdStamp = st
      File.read(CMD).each_line do |line|
        k, v = line.strip.split('=', 2)
        next unless k && v
        case k
        when 'ff' then @ff = [[v.to_i, 1].max, 8].min
        when 'instant_text' then @instantText = v == '1'
        when 'zoom' then @zoom = [[v.to_i, -2].max, 2].min
        when 'shape'
          w, h = v.split('x').map { |n| n.to_i }
          @shape = w && h && w > 0 && h > 0 ? [w, h] : nil
        when 'window'
          w, h = v.split('x').map { |n| n.to_i }
          @window = w && h && w > 0 && h > 0 ? [w, h] : nil
        when 'shiny' then @shinyOdds = [v.to_i, 0].max
        when 'book'
          @bookWanted = true if @bookAsk && v.to_i != @bookAsk
          @bookAsk = v.to_i
        end
      end
    rescue StandardError
      nil
    end

    # ZOOM: the camera, through the game's own screen size. Zoomed out (LT), the game draws a bigger picture, so
    # more of the map shows in the same room; zoomed in (RT), a smaller one. Only on the plain map: a message, a
    # menu, a battle or another scene gets the game's own size back first (they're laid out for it).
    #
    # It's decided with hysteresis, never by a single frame. Walking in a big game starts and stops events all the
    # time (step triggers, a move route on the player, an autorun that ends at once): resizing for each one rebuilt
    # the map's sprites and the picture went small and big while the player walked. So an event or a move route keeps
    # the zoom unless it runs ZOOM_BUSY seconds (a real cutscene), the zoom comes back only after ZOOM_BACK seconds
    # of plain map, and a game whose events still pull the zoom off ZOOM_FLIPS times in a minute gets ZOOM turned off
    # for the play (PokeDaisy says so: zoom_off in the JSON).
    ZOOM_STEPS = { -2 => 1.5, -1 => 1.25, 0 => 1.0, 1 => 0.75, 2 => 0.5 }.freeze
    ZOOM_BACK = 1.0
    ZOOM_BUSY = 2.0
    ZOOM_FLIPS = 3

    def zoom_scale
      ZOOM_STEPS[@zoom] || 1.0
    end

    # Where the game is, for the zoom: :map (the plain map), :busy (an event or a forced move route on the map: they
    # come and go while walking) or :scene (a message, a menu, a battle, another scene: the game's own size at once).
    def zoom_place
      return :scene unless $scene && $scene.class.to_s == 'Scene_Map'
      return :scene if in_battle?
      return :scene if $game_temp && $game_temp.respond_to?(:message_window_showing) && $game_temp.message_window_showing
      return :scene if @menuOpen
      return :scene if $game_temp && $game_temp.respond_to?(:in_menu) && $game_temp.in_menu
      return :busy if $game_player && $game_player.respond_to?(:move_route_forcing) && $game_player.move_route_forcing
      it = $game_system && $game_system.respond_to?(:map_interpreter) ? $game_system.map_interpreter : nil
      return :busy if it && it.respond_to?(:running?) && it.running?
      :map
    end

    def quiet_map?
      zoom_place == :map
    end

    attr_reader :zoomOff

    def zoomed?
      (@zoomShown || 1.0) != 1.0 || !@wideShown.nil?
    end

    # WIDE VIEW (PokeDaisy's shape= ask): on the plain map the picture takes the shape of PokeDaisy's room for it, so
    # more of the map shows beside; menus and battles keep the game's own shape (PokeDaisy's window fits them in).
    def apply_zoom
      return unless Graphics.respond_to?(:resize_screen)
      t = now
      place = zoom_place
      @busySince = place == :busy ? (@busySince || t) : nil
      @quietSince = place == :map ? (@quietSince || t) : nil
      want = zoom_scale
      wide = @shape
      on = !@zoomOff && (want != 1.0 || wide)
      if on && zoomed?
        # Zoomed: kept on the map and through a short event; a scene, or an event that lasts, takes it off.
        on = place == :map || (place == :busy && t - @busySince < ZOOM_BUSY)
        zoom_flip(t) if !on && place == :busy
      elsif on
        on = place == :map && t - @quietSince >= ZOOM_BACK
      end
      want, wide = 1.0, nil unless on
      return if want == (@zoomShown || 1.0) && wide == @wideShown
      set_screen(want, wide)
    rescue Exception
      @zoomShown = want
      @wideShown = wide
    end

    # An event that took the zoom off: counted, and the zoom given up for the play if they keep coming.
    def zoom_flip(t)
      @zoomFlips = (@zoomFlips || []).select { |x| t - x < 60.0 }
      @zoomFlips << t
      return if @zoomFlips.size < ZOOM_FLIPS
      @zoomOff = true
      note(:zoom_off, RuntimeError.new("events took the zoom off #{@zoomFlips.size} times in a minute"))
    end

    # ZOOM as it's shown now, a share of the game's own size (the zoomed out picture's things are smaller: 67%).
    def zoom_percent
      return 100 unless zoomed? && @baseSize
      h = Graphics.height.to_i
      h > 0 ? (100.0 * @baseSize[1] / h).round : 100
    end

    # The menus and battles: the game's own size while they're open.
    def unzoom
      set_screen(1.0) if zoomed?
      @quietSince = nil
    rescue Exception
      nil
    end

    # The player's own Tilemap draws a fixed number of tiles around the camera, enough for RPG Maker XP's 640x480
    # screen, whatever size the screen is: a bigger picture had the map's tiles stop part way, with black (and the
    # events on it) beyond (Reborn, Desolation and Rejuvenation zoomed out, or wide). Games that draw their map with
    # their own Ruby tilemap follow the size and aren't held.
    NATIVE_TILES = [640, 480].freeze

    def set_screen(k, wide = nil)
      @baseSize = [Graphics.width, Graphics.height] unless @baseSize && zoomed?
      bw, bh = @baseSize
      asked = k
      cap = (k > 1.0 || wide) && native_tilemap? ? [[NATIVE_TILES[0], bw].max, [NATIVE_TILES[1], bh].max] : nil
      k = [k, (cap[0] / 32 * 32) / bw.to_f, (cap[1] / 32 * 32) / bh.to_f].min if cap && k > 1.0
      k = 1.0 if (k - 1.0).abs < 0.01
      # The game's own size exactly at 100% (rounded to 32, a 360 tall game would come back 352).
      h = k == 1.0 ? bh : ((bh * k) / 32).round * 32
      w = wide ? ((h * wide[0] / wide[1].to_f) / 8).round * 8 : (k == 1.0 ? bw : ((bw * k) / 32).round * 32)
      w = (k == 1.0 ? bw : ((bw * k) / 32).round * 32) if w < bw * k
      w = [w, [cap[0], k == 1.0 ? bw : ((bw * k) / 32).round * 32].max].min if cap
      if cap && [w, h] == [Graphics.width, Graphics.height]
        # Held at the size it already has (a step past the tiles' 640x480): nothing to rebuild.
        @zoomShown = asked
        @wideShown = wide
        return
      end
      cam = camera_before
      Graphics.resize_screen(w, h)
      real_resize(w, h)
      nominal_size(w, h)
      @fsResizes = (@fsResizes || 0) + 1
      # Some players size their window to the new picture: it gets PokeDaisy's size back at once (no flash).
      Graphics.resize_window(@window[0], @window[1]) if @window && Graphics.respond_to?(:resize_window)
      screen_constants(w, h)
      map_viewports(w, h)
      if $scene.respond_to?(:disposeSpritesets) && $scene.respond_to?(:createSpritesets)
        $scene.disposeSpritesets
        renew_map_renderer
        $scene.createSpritesets
      end
      camera_after(cam, w, h)
      @zoomShown = asked
      @wideShown = wide
    end

    # Where the camera was before a resize, and whether the game had it on the player. A scene can move it off the
    # player (Scroll Map); the resize then keeps the same middle of the picture rather than going back to the player.
    # Going back cut the scene short: a game that updates only the events near the picture (Realidea) left the one the
    # scene waited on out of reach, half a step into its walk, and the scene never ended.
    def camera_before
      return nil unless $game_map && $game_player && $game_player.respond_to?(:center) &&
                        $game_map.respond_to?(:display_x=) && $game_map.respond_to?(:display_y=)
      dx = $game_map.display_x
      dy = $game_map.display_y
      $game_player.center($game_player.x, $game_player.y)
      # Within a tile (128) of where the game puts it for the player: on the player, mid step included.
      on = ($game_map.display_x - dx).abs <= 128 && ($game_map.display_y - dy).abs <= 128
      $game_map.display_x = dx
      $game_map.display_y = dy
      [dx, dy, Graphics.width, Graphics.height, on]
    rescue Exception => e
      note(:camera, e)
      nil
    end

    def camera_after(cam, w, h)
      if cam.nil? || cam[4]
        $game_player.center($game_player.x, $game_player.y) if $game_player && $game_player.respond_to?(:center)
        return
      end
      dx, dy, ow, oh = cam
      gm = defined?(::Game_Map) ? ::Game_Map : nil
      $game_map.display_x = dx + ((ow - w) / 2) * subpixels(gm, :X_SUBPIXELS, :REAL_RES_X, :TILE_WIDTH)
      $game_map.display_y = dy + ((oh - h) / 2) * subpixels(gm, :Y_SUBPIXELS, :REAL_RES_Y, :TILE_HEIGHT)
    rescue Exception => e
      note(:camera, e)
    end

    # Older Essentials (Sprite_Resizer) answers Graphics.width and height from its own @@width / @@height, which only
    # its own resize_screen sets, and that one isn't defined on mkxp. So after a resize the scripts still saw the old
    # size: on WIDE the map, the camera and the fade drew for 512 and the rest of the picture stayed black (Empire).
    # The nominal size follows, and the fade's viewport (made 640x480) grows to cover the new picture.
    # Sprite_Resizer on mkxp keeps the player's own resize as Graphics.oldresizescreen and has its resize_screen call it
    # through pbSetResizeFactor. A game can end up with an empty pbSetResizeFactor (Reminiscencia: its scripts check
    # Kernel.respond_to?, which a newer Ruby answers false for a method defined at the top level, and put an empty one
    # in), so the scripts saw the new size while the picture kept the old one, the game's 4:3 between black bars on
    # WIDE. The player's own resize is called then, at the size Sprite_Resizer would have asked for.
    def real_resize(w, h)
      return unless Graphics.respond_to?(:oldresizescreen) && Graphics.respond_to?(:snap_to_bitmap)
      f = $ResizeFactor.is_a?(Numeric) && $ResizeFactor > 0 ? $ResizeFactor : 1.0
      rw = ((w + $ResizeOffsetX.to_f * 2) * f).round
      rh = ((h + $ResizeOffsetY.to_f * 2) * f).round
      b = Graphics.snap_to_bitmap
      return unless b
      same = b.width == rw && b.height == rh
      b.dispose
      Graphics.oldresizescreen(rw, rh) unless same
    rescue Exception => e
      note(:resize, e)
    end

    def nominal_size(w, h)
      return unless Graphics.class_variable_defined?(:@@width) && Graphics.class_variable_defined?(:@@height)
      Graphics.send(:class_variable_set, :@@width, w)
      Graphics.send(:class_variable_set, :@@height, h)
      return unless Graphics.class_variable_defined?(:@@fadeoutvp)
      vp = Graphics.send(:class_variable_get, :@@fadeoutvp)
      return unless vp.is_a?(Viewport) && !vp.disposed?
      r = vp.rect
      return unless r # an older Viewport can have no rect yet (Opalo)
      vp.rect = Rect.new(0, 0, [r.width, w].max, [r.height, h].max) if r.width < w || r.height < h
    rescue Exception => e
      note(:nominal, e)
    end

    # Where a game keeps the screen's size as a constant (v19+ Settings, older DEFAULTSCREENWIDTH), it follows.
    def screen_constants(w, h)
      v = $VERBOSE
      $VERBOSE = nil
      if defined?(::Settings) && ::Settings.const_defined?(:SCREEN_WIDTH)
        ::Settings.send(:remove_const, :SCREEN_WIDTH)
        ::Settings.const_set(:SCREEN_WIDTH, w)
        ::Settings.send(:remove_const, :SCREEN_HEIGHT)
        ::Settings.const_set(:SCREEN_HEIGHT, h)
      end
      if Object.const_defined?(:DEFAULTSCREENWIDTH)
        Object.send(:remove_const, :DEFAULTSCREENWIDTH)
        Object.const_set(:DEFAULTSCREENWIDTH, w)
        Object.send(:remove_const, :DEFAULTSCREENHEIGHT)
        Object.const_set(:DEFAULTSCREENHEIGHT, h)
      end
      camera_center(w, h)
    ensure
      $VERBOSE = v
    end

    # Essentials v20 and later work the camera's center out once, at load, from the screen's size
    # (Game_Player::SCREEN_CENTER_X / _Y). Left as it was, the wider picture kept the player where the narrow one had
    # it: on WIDE the player sat left of center and the map ran off the left edge (Eon Guardians). The center moves by half of
    # what the size changed, from the game's own value, so a game that shifted its camera keeps its shift.
    def camera_center(w, h)
      return unless defined?(::Game_Player) && own_const?(::Game_Player, :SCREEN_CENTER_X) &&
                    own_const?(::Game_Player, :SCREEN_CENTER_Y) && @baseSize
      @centerBase ||= [::Game_Player::SCREEN_CENTER_X, ::Game_Player::SCREEN_CENTER_Y, @baseSize[0], @baseSize[1]]
      cx, cy, bw, bh = @centerBase
      gm = defined?(::Game_Map) ? ::Game_Map : nil
      sx = subpixels(gm, :X_SUBPIXELS, :REAL_RES_X, :TILE_WIDTH)
      sy = subpixels(gm, :Y_SUBPIXELS, :REAL_RES_Y, :TILE_HEIGHT)
      ::Game_Player.send(:remove_const, :SCREEN_CENTER_X)
      ::Game_Player.const_set(:SCREEN_CENTER_X, cx + ((w - bw) / 2) * sx)
      ::Game_Player.send(:remove_const, :SCREEN_CENTER_Y)
      ::Game_Player.const_set(:SCREEN_CENTER_Y, cy + ((h - bh) / 2) * sy)
    rescue Exception => e
      note(:center, e)
    end

    # Essentials v20 and later make the map's viewports once, when the scripts load, at the screen's size
    # (Spriteset_Map's @@viewport0, 1 and 3, Spriteset_Global's @@viewport2), and every new spriteset reuses them. So
    # on WIDE the map was drawn only as wide as the game's own screen and the rest stayed black (Eon Guardians, once
    # the camera was centered). Other games keep a full-screen viewport of their own over the map: Rejuvenation's
    # camera zoom draws a picture of the screen in one at z 99999, made at the game's own size, so on WIDE its left
    # part was a still copy with a seam where the live map went on. A viewport that covers the whole screen follows
    # its size, whoever made it; smaller ones are left alone.
    def map_viewports(w, h)
      @screenSizes ||= [@baseSize.dup]
      %w[Spriteset_Map Spriteset_Global].each do |name|
        next unless Object.const_defined?(name)
        k = Object.const_get(name)
        k.class_variables.each do |cv|
          next unless cv.to_s.start_with?('@@viewport')
          vp = k.send(:class_variable_get, cv)
          vp.rect = Rect.new(0, 0, w, h) if screen_viewport?(vp)
        end
      end
      begin
        ObjectSpace.each_object(Viewport) { |vp| vp.rect = Rect.new(0, 0, w, h) if screen_viewport?(vp) }
      rescue Exception => e
        note(:viewports, e)
      end
      @screenSizes << [w, h] unless @screenSizes.include?([w, h])
    rescue Exception => e
      note(:viewports, e)
    end

    def screen_viewport?(vp)
      return false unless vp.is_a?(Viewport) && !vp.disposed?
      r = vp.rect
      r && r.x == 0 && r.y == 0 && @screenSizes.include?([r.width, r.height])
    end

    # Essentials v21 draws the map's tiles with one TilemapRenderer, sized from the screen when it's made, and
    # disposeSpritesets keeps it: createSpritesets makes a new one only when there's none. Dropped here, between the
    # two, it's made again at the new size (the old one stopped the tiles at the game's own width on WIDE).
    # Whether the map is drawn by the player's own Tilemap (a class with no Ruby source), as the plain map's
    # spritesets hold it now; a loader that wraps one (Essentials' TilemapLoader) is looked into.
    def native_tilemap?
      return false unless defined?(::Tilemap) && $scene
      sets = $scene.instance_variable_defined?(:@spritesets) ? $scene.instance_variable_get(:@spritesets) : nil
      sets = sets.values if sets.is_a?(Hash)
      if (!sets || sets.empty?) && $scene.instance_variable_defined?(:@spriteset)
        sets = [$scene.instance_variable_get(:@spriteset)]
      end
      Array(sets).compact.any? do |ss|
        t = ss.instance_variable_defined?(:@tilemap) ? ss.instance_variable_get(:@tilemap) : nil
        3.times { t = t.instance_variable_get(:@tilemap) if t && !t.is_a?(::Tilemap) && t.instance_variable_defined?(:@tilemap) }
        t.is_a?(::Tilemap) && native_class?(t.class)
      end
    rescue Exception => e
      note(:tiles, e)
      false
    end

    def native_class?(c)
      m = c.instance_method(:map_data=)
      !m.respond_to?(:source_location) || m.source_location.nil?
    rescue NameError
      false
    end

    def renew_map_renderer
      return unless $scene.instance_variable_defined?(:@map_renderer)
      r = $scene.instance_variable_get(:@map_renderer)
      return unless r && r.respond_to?(:dispose) && r.respond_to?(:disposed?)
      r.dispose unless r.disposed?
      $scene.instance_variable_set(:@map_renderer, nil)
    rescue Exception => e
      note(:renderer, e)
    end

    # How many of the map's position units make one pixel (4 in every Essentials so far).
    def subpixels(gm, sub, res, tile)
      return gm.const_get(sub) if gm && gm.const_defined?(sub)
      return gm.const_get(res) / gm.const_get(tile) if gm && gm.const_defined?(res) && gm.const_defined?(tile)
      4
    end

    def hook_zoom
      @zoomHooked = true
      return unless defined?(::Scene_Map)
      # The pause menu runs inside call_menu, so it counts as open until call_menu returns. Some games never set
      # in_menu for it (Reminiscencia's own menu), or a script clears it while the menu is up (GS Vitro's
      # follower): the zoom came back a second after the menu opened and the menu was drawn zoomed.
      [:call_menu, :call_ItemMenu].each do |name|
        chain(::Scene_Map, name) do |obj, args, orig|
          PokeDaisyCompanion.unzoom
          PokeDaisyCompanion.menuOpen = true
          begin
            orig.call(*args)
          ensure
            PokeDaisyCompanion.menuOpen = false
          end
        end
      end
    rescue Exception
      nil
    end

    # ---- the JSON ----
    def esc(s)
      s = s.to_s
      s = s.encode('UTF-8', :invalid => :replace, :undef => :replace) if s.respond_to?(:encode)
      s.gsub(/[\\"\x00-\x1f]/) do |c|
        case c
        when '\\' then '\\\\'
        when '"' then '\\"'
        when "\n" then '\\n'
        else format('\\u%04x', c.unpack('C')[0])
        end
      end
    end

    def json(v)
      case v
      when Hash then '{' + v.map { |k, x| "\"#{esc(k)}\":#{json(x)}" }.join(',') + '}'
      when Array then '[' + v.map { |x| json(x) }.join(',') + ']'
      when String then "\"#{esc(v)}\""
      when Integer, Float then v.to_s
      when true then 'true'
      when false then 'false'
      when nil then 'null'
      else "\"#{esc(v)}\""
      end
    end

    def dump
      return unless OUT
      h = { 'v' => 1, 'scene' => ($scene ? $scene.class.to_s : '') }
      p = player
      if p
        h['player'] = safe(:pname, '') { p.name.to_s }
        party = safe(:party, []) { p.respond_to?(:party) ? p.party : [] } || []
        h['party'] = party.compact[0, 6].map { |m| mon(m) }.compact
        h['badges'] = badges(p)
        h['money'] = safe(:money, -1) { p.money.to_i }
        h['time'] = play_seconds
        dex = dex_counts(p)
        h['seen'], h['caught'] = dex if dex
      end
      sf = save_file
      h['save'] = sf if sf
      h['autosaved'] = PokeDaisyAutosave.count if defined?(PokeDaisyAutosave) && PokeDaisyAutosave.count > 0
      # The game's own size, not the zoomed one: PokeDaisy lays its window out by its shape, and a zoomed size
      # rounded to 32 has another shape (the window changed size each time the zoom came and went).
      own = zoomed? && @baseSize ? @baseSize : nil
      h['screen_w'] = safe(:gw, 0) { own ? own[0] : Graphics.width }
      h['screen_h'] = safe(:gh, 0) { own ? own[1] : Graphics.height }
      h['zoom_pct'] = safe(:zoompct, 100) { zoom_percent }
      h['zoom_off'] = 1 if @zoomOff
      # FULL SCREEN: PokeDaisy gives the window the whole screen only while the wide picture shows (the map).
      h['wide_shown'] = 1 if @wideShown
      if @padMode
        h['pad'] = @padMode
        h['pad_keys'] = @padKeys if @padKeys
        h['pad_roles'] = @padRoles if @padRoles
        h['pad_feed'] = 1 if @feedOn
      end
      if $game_map
        id = safe(:mapid, 0) { $game_map.map_id }
        h['map_id'] = id
        h['map'] = map_name(id)
        h['wild'] = encounters(id)
      end
      battle = in_battle?
      @battle = nil unless battle
      h['battle'] = battle ? true : false
      if battle
        h['foes'] = foes
        t = foe_team
        h['foe_team'] = t if t
        me = safe(:mine, nil) { mine }
        h['mine'] = me if me
      end
      text = json(h)
      return if text == @lastText
      tmp = OUT + '.tmp'
      File.open(tmp, 'wb') { |f| f.write(text) }
      begin
        File.rename(tmp, OUT)
      rescue StandardError
        File.open(OUT, 'wb') { |f| f.write(text) }
      end
      @lastText = text
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      @failures[:dump] += 1
      note(:dump, e)
    end
  end
end

# THE BOOK (BAG, DEX and GUIDE in PokeDaisy's GAME MENU): what's in the bag, every species with its seen / caught
# mark, and the wild Pokemon of every area, written to POKEDAISY_PC_BOOK every few seconds while it changes. The
# names, the types and the areas are read once a play (the game's data doesn't change); each write only asks the
# bag and the seen / caught marks again. Shapes, as for the rest: v19+ ($bag, GameData, symbols), Essentials v16 to
# v18 ($PokemonBag, PBItems / PBSpecies, $Trainer.seen / owned, Data/encounters.dat) and Reborn's own ($cache).
module PokeDaisyCompanion
  BOOK = ENV['POKEDAISY_PC_BOOK']
  # Every 15 s (30 LEAN), and at once when PokeDaisy asks (book=N, as its GAME MENU opens): a big game's bag and dex
  # took ~100 ms to read (Fire Ash), a stutter every 3 s while walking.
  BOOK_EVERY = LEAN ? 30.0 : 15.0
  BAG_MAX = 400
  DEX_MAX = 2500
  AREA_MAX = 300
  AREA_WILD = 24
  # The game's encounter kinds, as the GUIDE names them.
  ENC_KINDS = [[/land|grass/i, 'GRASS'], [/cave/i, 'CAVE'], [/water|surf/i, 'SURF'], [/rod|fish/i, 'FISHING'],
               [/rock|smash/i, 'ROCK SMASH'], [/headbutt|tree/i, 'HEADBUTT'], [/contest/i, 'CONTEST']].freeze
  # Essentials v16 to v18's encounter kinds, by number (EncounterTypes).
  OLD_ENC = %w[Land Cave Water RockSmash OldRod GoodRod SuperRod HeadbuttLow HeadbuttHigh LandMorning LandDay
               LandNight BugContest].freeze

  class << self
    def book_tick(t, asked = false)
      return unless BOOK && player
      return if !asked && @bookAt && t - @bookAt < BOOK_EVERY
      @bookAt = t
      timed(:book) { write_book }
    end

    def write_book
      h = { 'v' => 1 }
      bag = safe(:bag, nil) { read_bag }
      h['bag'] = bag if bag
      dex = safe(:dexlist, nil) { read_dex }
      h['dex'] = dex if dex
      guide = @guide
      guide = @guide = (safe(:guide, []) { read_guide } || []) if guide.nil?
      h['guide'] = guide
      text = json(h)
      return if text == @bookText
      tmp = BOOK + '.tmp'
      File.open(tmp, 'wb') { |f| f.write(text) }
      begin
        File.rename(tmp, BOOK)
      rescue StandardError
        File.open(BOOK, 'wb') { |f| f.write(text) }
      end
      @bookText = text
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      @failures[:book] += 1
      note(:book, e)
    end

    # ---- BAG: [{name, items: [{n, q, d}]}], pocket by pocket ----
    def bag_object
      return $bag if defined?($bag) && $bag
      return $PokemonBag if defined?($PokemonBag) && $PokemonBag
      nil
    end

    def read_bag
      bag = bag_object
      return nil unless bag
      pockets = bag.respond_to?(:pockets) ? bag.pockets : bag.instance_variable_get(:@pockets)
      return nil unless pockets.is_a?(Array)
      names = pocket_names
      # Reborn style: a pocket lists the items, @contents keeps how many of each.
      contents = bag.instance_variable_get(:@contents)
      contents = nil unless contents.is_a?(Hash)
      out = []
      total = 0
      pockets.each_with_index do |list, i|
        next unless list.is_a?(Array)
        items = []
        list.each do |slot|
          break if total >= BAG_MAX
          it, qty = slot.is_a?(Array) ? [slot[0], slot[1]] : [slot, contents ? contents[slot] : 1]
          next if it.nil? || it == 0 || qty.to_i <= 0
          @itemText ||= {}
          @itemText[it] ||= [item_name(it).to_s, item_desc(it).to_s]
          n, d = @itemText[it]
          next if n.empty?
          items << { 'n' => n, 'q' => qty.to_i, 'd' => d }
          total += 1
        end
        next if items.empty? && i == 0
        name = names[names.size == pockets.size ? i : i - 1] if names
        name = "POCKET #{i}" if name.nil? || name.to_s.strip.empty?
        out << { 'name' => name.to_s, 'items' => items }
      end
      out
    end

    def pocket_names
      safe(:pockets, nil) do
        if defined?(::PokemonBag) && ::PokemonBag.respond_to?(:pocket_names)
          ::PokemonBag.pocket_names
        elsif defined?(::Settings) && ::Settings.respond_to?(:bag_pocket_names)
          ::Settings.bag_pocket_names
        elsif respond_to_global?(:pbPocketNames)
          pbPocketNames
        elsif defined?(::POCKETNAMES)
          ::POCKETNAMES
        end
      end
    end

    def item_desc(it)
      safe(:idesc, '') do
        if defined?(GameData::Item) && GameData::Item.respond_to?(:get)
          GameData::Item.get(it).description
        elsif defined?($cache) && $cache.respond_to?(:items) && $cache.items[it]
          d = $cache.items[it]
          d.respond_to?(:desc) ? d.desc : d.respond_to?(:description) ? d.description : ''
        elsif respond_to_global?(:pbGetMessage) && defined?(MessageTypes::ItemDescriptions)
          pbGetMessage(MessageTypes::ItemDescriptions, it)
        else
          ''
        end
      end
    end

    # ---- DEX: [{n, s (0 unseen, 1 seen, 2 caught), t}], in the national dex's order ----
    def dex_species
      return @dexSpecies if @dexSpecies
      list = []
      if defined?(GameData::Species) && GameData::Species.respond_to?(:each)
        if GameData::Species.respond_to?(:each_species)
          GameData::Species.each_species { |s| list << s.species }
        else
          GameData::Species.each { |s| list << s.species if !s.respond_to?(:form) || s.form == 0 }
        end
      elsif defined?($cache) && $cache.respond_to?(:pkmn) && $cache.pkmn.respond_to?(:keys)
        list = $cache.pkmn.keys
        list = list.sort if list.all? { |k| k.is_a?(Integer) }
      elsif defined?(PBSpecies) && PBSpecies.respond_to?(:maxValue)
        list = (1..PBSpecies.maxValue).to_a
      elsif defined?(PBSpecies) && PBSpecies.respond_to?(:getCount)
        list = (1..PBSpecies.getCount).to_a
      end
      list = list[0, DEX_MAX]
      @dexSpecies = list.map { |sp| [sp, species_name(sp).to_s, species_types(sp)] }
    end

    def dex_marks(p)
      dex = p.respond_to?(:pokedex) ? p.pokedex : nil
      if dex && dex.respond_to?(:owned?)
        return lambda { |sp| dex.owned?(sp) ? 2 : (dex.respond_to?(:seen?) && dex.seen?(sp)) ? 1 : 0 }
      end
      # Reborn style: dexList, a hash per species with its :seen? and :owned? marks.
      list = dex.respond_to?(:dexList) ? dex.dexList : (dex.instance_variable_get(:@dexList) rescue nil) if dex
      if list.respond_to?(:[])
        flag = lambda { |e, k| e.is_a?(Hash) ? e[k] : (e.respond_to?(k) ? e.send(k) : false) }
        return lambda do |sp|
          e = list[sp]
          next 0 if e.nil?
          next form_marks(e) if !e.is_a?(Hash) && e.respond_to?(:forms) && e.forms.is_a?(Hash)
          flag.call(e, :owned?) ? 2 : flag.call(e, :seen?) ? 1 : 0
        end
      end
      seen = p.respond_to?(:seen) ? p.seen : p.instance_variable_get(:@seen)
      owned = p.respond_to?(:owned) ? p.owned : p.instance_variable_get(:@owned)
      return nil unless seen || owned
      lambda do |sp|
        if owned && (owned[sp] rescue false) then 2
        elsif seen && (seen[sp] rescue false) then 1
        else 0
        end
      end
    end

    # Rejuvenation: a PokedexListEntry per species, its marks per form ({:seen => bool, :owned => count}).
    def form_marks(e)
      best = 0
      e.forms.each_value do |f|
        next unless f.is_a?(Hash)
        best = 2 if f[:owned].to_i > 0 || f[:owned] == true
        best = 1 if best == 0 && f[:seen]
      end
      best
    end

    def read_dex
      p = player
      mark = dex_marks(p)
      return nil unless mark
      dex_species.map do |sp, name, types|
        s = (mark.call(sp) rescue 0) || 0
        { 'n' => name, 's' => s, 't' => types }
      end
    end

    # ---- GUIDE: [{map, ids, wild: [{n, lo, hi, k}]}], each area's wild Pokemon, areas of one name merged ----
    def read_guide
      by_map = all_encounters
      return [] if by_map.empty?
      areas = []
      at = {}
      by_map.keys.sort_by { |k| k.to_i }.each do |id|
        rows = by_map[id]
        next if rows.empty?
        name = map_name_now(id).to_s
        name = "MAP #{id}" if name.strip.empty?
        a = at[name]
        unless a
          break if areas.size >= AREA_MAX
          a = at[name] = { 'map' => name, 'ids' => [], 'wild' => [], :seen => {} }
          areas << a
        end
        a['ids'] << id.to_i
        rows.each do |sp, lo, hi, kind|
          k = [sp.to_s, kind]
          if (w = a[:seen][k])
            w['lo'] = [w['lo'], lo].min
            w['hi'] = [w['hi'], hi].max
          elsif a['wild'].size < AREA_WILD
            w = { 'n' => species_name(sp).to_s, 'lo' => lo, 'hi' => hi, 'k' => kind }
            a[:seen][k] = w
            a['wild'] << w
          end
        end
      end
      areas.each { |a| a.delete(:seen) }
      areas
    end

    def enc_kind(name)
      s = name.to_s
      ENC_KINDS.each { |re, label| return label if s =~ re }
      s.upcase
    end

    # Every map's wild Pokemon: { map id => [[species, min, max, kind]] }.
    def all_encounters
      out = {}
      add = lambda do |id, kind, sp, lo, hi|
        next if sp.nil? || sp == 0
        (out[id] ||= []) << [sp, lo.to_i, (hi || lo).to_i, enc_kind(kind)]
      end
      if defined?(GameData::Encounter) && GameData::Encounter.respond_to?(:each)
        ver = ($PokemonGlobal.respond_to?(:encounter_version) ? $PokemonGlobal.encounter_version : 0) rescue 0
        best = {}
        GameData::Encounter.each do |e|
          v = e.respond_to?(:version) ? e.version : 0
          next unless v == ver || v == 0
          best[e.map] = e if best[e.map].nil? || v == ver
        end
        best.each do |id, e|
          next unless e.respond_to?(:types)
          e.types.each { |kind, list| (list || []).each { |s| add.call(id, kind, s[1], s[2], s[3]) } }
        end
      else
        data = encounter_data
        (data || {}).each do |id, d|
          types = d.is_a?(Array) ? d[1] : d
          if types.is_a?(Hash) # by kind's name or number
            types.each { |kind, list| enc_list(list) { |sp, lo, hi| add.call(id, kind_name(kind), sp, lo, hi) } }
          elsif types.is_a?(Array)
            types.each_with_index { |list, kind| enc_list(list) { |sp, lo, hi| add.call(id, kind_name(kind), sp, lo, hi) } }
          end
        end
      end
      out
    end

    # One kind's list: [species, min, max] rows (Essentials) or Reborn's species => [[chance, min, max]].
    def enc_list(list)
      if list.is_a?(Hash)
        list.each { |sp, xs| Array(xs).each { |x| yield sp, x[1], x[2] if x.is_a?(Array) } }
      elsif list.is_a?(Array)
        list.each { |x| yield x[0], x[1], x[2] if x.is_a?(Array) }
      end
    end

    def kind_name(k)
      return k.to_s unless k.is_a?(Integer)
      names = (EncounterTypes::Names rescue nil) if defined?(EncounterTypes)
      (names.is_a?(Array) && names[k]) || OLD_ENC[k] || k.to_s
    end

    # Reborn style: $cache.mapdata[id] is the map's metadata, one attribute per kind (Land, Cave, Water, OldRod...),
    # each species => [[chance, min, max]] or nil.
    MAPDATA_KINDS = %w[Land Cave Water RockSmash OldRod GoodRod SuperRod Headbutt LandMorning LandDay LandNight
                       BugContest Lava].freeze

    def mapdata_encounters
      md = $cache.mapdata
      ids = md.respond_to?(:keys) ? md.keys : (0...md.size).to_a
      out = {}
      ids.each do |id|
        d = (md[id] rescue nil)
        next if d.nil?
        kinds = {}
        MAPDATA_KINDS.each do |k|
          next unless d.respond_to?(k)
          list = (d.send(k) rescue nil)
          kinds[k] = list if list.is_a?(Hash) && !list.empty?
        end
        out[id] = kinds unless kinds.empty?
      end
      out
    end

    # Essentials v16 to v18 and Reborn: the game's own loader, else its data file.
    def encounter_data
      if defined?($cache) && $cache.respond_to?(:encounters) && $cache.encounters.is_a?(Hash)
        return $cache.encounters
      end
      return mapdata_encounters if defined?($cache) && $cache.respond_to?(:mapdata) && $cache.mapdata
      return pbLoadEncountersData if respond_to_global?(:pbLoadEncountersData)
      %w[Data/encounters.dat Data/encounters.rxdata].each do |f|
        d = (load_data(f) rescue nil)
        return d if d.is_a?(Hash)
      end
      nil
    end
  end
end

# Every frame passes through Graphics.update: the companion looks in every tenth one. FAST FORWARD skips the
# frame waits of all but every Nth frame.
# ENGLISH FIRST: some games list another language before English in their LANGUAGES setting (a Spanish game with an
# English translation), so a first start picks that one, or the game never asks. A new options object (a first
# start, no save yet) starts on English, and the game's language chooser starts on English, when the game has an
# English entry whose text file is there. The player can still pick another one, and a save keeps that choice: an
# options object read from a save is never made anew. Both are wrapped as the game's scripts define them, since the
# game may ask before its first frame. The game's files are never changed.
module PokeDaisyCompanion
  class << self
    def english_index
      list = nil
      begin
        list = ::Settings::LANGUAGES if defined?(::Settings) && ::Settings.is_a?(Module) &&
                                        ::Settings.const_defined?(:LANGUAGES)
      rescue Exception
        list = nil
      end
      list = ::LANGUAGES if !list.is_a?(Array) && defined?(::LANGUAGES)
      return nil unless list.is_a?(Array)
      list.each_with_index do |l, i|
        next unless l.is_a?(Array) && l[0].to_s =~ /english|ingl.s/i
        return i > 0 && english_file?(l[1]) ? [list, i] : nil
      end
      nil
    rescue Exception
      nil
    end

    def english_file?(f)
      f = f.to_s
      return false if f.empty?
      [f, f + '.dat', "messages_#{f}_core.dat", "messages_#{f}_game.dat"].any? { |n| File.exist?('Data/' + n) }
    end

    def english_options(o)
      hit = english_index
      return unless hit
      o.instance_variable_set(:@language, hit[1]) if (o.instance_variable_get(:@language) || 0) == 0
    rescue Exception
      nil
    end

    def choose_language(obj, orig)
      hit = english_index
      return orig.call unless hit
      names = hit[0].map { |l| l[0] }
      if Kernel.respond_to?(:pbShowCommands)
        Kernel.pbShowCommands(nil, names, hit[1], hit[1])
      else
        obj.send(:pbShowCommands, nil, names, hit[1], hit[1])
      end
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      orig.call
    end

    # Wraps NAME of KLASS again each time the game (re)defines it. Each wrapper keeps the definition it wrapped
    # under a name of its own: a game's plugin that aliases the method and then redefines it calls the older
    # wrapper, which must call the older definition, not the newest (that would go round forever).
    def wrap_latest(klass, name, &hook)
      @wrapping ||= false
      return if @wrapping
      @wrapping = true
      @wraps = (@wraps || 0) + 1
      orig = :"pokedaisy_latest_#{name}_#{@wraps}"
      klass.send(:alias_method, orig, name)
      klass.send(:define_method, name) do |*args|
        me = self
        hook.call(me, args, lambda { |*a| me.send(orig, *a) })
      end
      klass.send(:private, name) if name == :initialize
    rescue Exception
      nil
    ensure
      @wrapping = false
    end
  end
end

class Object
  def self.method_added(name)
    super
    if self == ::Object && name == :pbChooseLanguage
      PokeDaisyCompanion.wrap_latest(::Object, :pbChooseLanguage) do |obj, args, orig|
        PokeDaisyCompanion.choose_language(obj, orig)
      end
    end
  end

  def self.inherited(sub)
    super
    return unless sub.name.to_s == 'PokemonSystem'
    def sub.method_added(name)
      super
      return unless name == :initialize
      PokeDaisyCompanion.wrap_latest(self, :initialize) do |obj, args, orig|
        r = orig.call(*args)
        PokeDaisyCompanion.english_options(obj)
        r
      end
    end
  rescue Exception
    nil
  end
end

module Graphics
  class << self
    alias_method :pokedaisy_update, :update unless method_defined?(:pokedaisy_update)
    def update(*args)
      n = PokeDaisyCompanion.ff
      if n > 1 && respond_to?(:frame_count) && frame_count % n != 0 && respond_to?(:frame_count=)
        self.frame_count += 1
        PokeDaisyCompanion.tick
        return
      end
      pokedaisy_update(*args)
      PokeDaisyCompanion.frame_stat
      PokeDaisyCompanion.tick
    end
  end
end

# SAVES IN THE GAME'S FOLDER (POKEDAISY_PC_SAVE_DIR, the game's own folder; PokeDaisy leaves it unset when the
# player turned it off or the folder can't be written). A fan game on Windows saves in AppData\Roaming\<game>
# (Essentials v19 and later: System.data_directory, read into SaveData::FILE_PATH as the scripts load) or Saved
# Games\<game> (older: RTP.getSaveFolder). Both answer the game's folder here instead, so the same Game.rxdata plays
# on the PC and on a phone that syncs the folder (the Android app saves there too). The first time, the saves already
# in the old place are copied over (never moved: the old files stay as they were, a backup), each only when the
# game's folder has no file of that name.
module PokeDaisySaves
  DIR = ENV['POKEDAISY_PC_SAVE_DIR'].to_s.gsub('\\', '/').sub(/\/+\z/, '')
  @carried = {}

  class << self
    def on?
      !DIR.empty? && File.directory?(DIR)
    end

    # Where the game saves now, with the slash the engines' own answers end in.
    def dir
      DIR + '/'
    end

    def saves_in(d)
      Dir.entries(d).select { |n| n =~ /\.rxdata\z/i && File.file?(File.join(d, n)) }
    rescue Exception
      []
    end

    # Copies the saves in OLD (the place the game would have used) into the game's folder, once per place.
    def carry(old)
      return if old.nil?
      from = old.to_s.gsub('\\', '/').sub(/\/+\z/, '')
      return if from.empty? || @carried[from]
      @carried[from] = true
      return unless File.directory?(from)
      return if File.expand_path(from).downcase == File.expand_path(DIR).downcase
      # File by file: one the game's folder has already (by name) is never written over, and a game folder that
      # ships data files of its own (Awakening's "PWT Lobby.rxdata") still gets the saves it lacks.
      have = saves_in(DIR).map { |n| n.downcase }
      saves_in(from).each do |n|
        next if have.include?(n.downcase)
        data = File.open(File.join(from, n), 'rb') { |f| f.read }
        tmp = File.join(DIR, n + '.pokedaisy-tmp')
        File.open(tmp, 'wb') { |f| f.write(data) }
        back = File.open(tmp, 'rb') { |f| f.read }
        if back == data
          File.rename(tmp, File.join(DIR, n))
          PokeDaisyCompanion.log_line("saves: copied #{n} from #{from} into the game's folder") if defined?(PokeDaisyCompanion)
        else
          File.delete(tmp) rescue nil
        end
      end
    rescue Exception => e
      PokeDaisyCompanion.note(:saves, e) if defined?(PokeDaisyCompanion)
    end
  end
end

if PokeDaisySaves.on?
  # Essentials v19 and later: mkxp-z's System.data_directory (MKXP's in some builds).
  [(System rescue nil), (MKXP rescue nil)].compact.uniq.each do |m|
    next unless m.respond_to?(:data_directory)
    (class << m; self; end).class_eval do
      alias_method :pokedaisy_data_directory, :data_directory unless method_defined?(:pokedaisy_data_directory)
      def data_directory(*a)
        PokeDaisySaves.carry(pokedaisy_data_directory(*a))
        PokeDaisySaves.dir
      end
    end
  end

  # Older Essentials: RTP.getSaveFolder, defined by the game's scripts after this file runs, is wrapped as it's
  # defined (the module opened here first; the game's own `module RTP` reopens it).
  module RTP
    def self.singleton_method_added(name)
      return unless name == :getSaveFolder && !@pokedaisyWrapping
      @pokedaisyWrapping = true
      (class << self; self; end).class_eval do
        alias_method :pokedaisy_getSaveFolder, :getSaveFolder
        def getSaveFolder(*a)
          PokeDaisySaves.carry((pokedaisy_getSaveFolder(*a) rescue nil))
          PokeDaisySaves.dir
        end
      end
      @pokedaisyWrapping = false
    end
  end
end

# RESTART. A game's own option that needs a restart (Indigo's VSync: "Restart now?") starts its exe again itself
# (system, spawn, exec or mkxp-z's System.launch with "Game.exe") and closes. Under PokeDaisy that failed ("Windows
# cannot find 'Game.exe'") and the game was gone; started, it would have run outside PokeDaisy anyway (no controller,
# no wings). So that one launch isn't made: POKEDAISY_PC_RESTART is written instead, and PokeDaisy starts the game
# again in its place once this one has closed. Every other command runs as it always did.
module PokeDaisyCompanion
  RESTART = ENV['POKEDAISY_PC_RESTART']
  EXE = ENV['POKEDAISY_PC_EXE']

  class << self
    # True when ARGS (a command line, or a program and its arguments) start the game's own exe.
    def self_launch?(args)
      words = []
      args.each do |a|
        a = a[0] if a.is_a?(Array) # spawn's [program, argv0]
        words << a if a.is_a?(String)
      end
      line = words.join(' ').downcase
      return false if line.empty? || line.include?('://')
      names = ['game']
      names << File.basename(EXE, '.*').downcase if EXE && !EXE.empty?
      line.split(/["'\s\\\/]+/).any? { |w| names.include?(w.sub(/\.exe\z/, '')) }
    rescue Exception
      false
    end

    # Notes the restart for PokeDaisy. True when it was noted (the launch is then left out).
    def restart_instead(args)
      return false unless RESTART && self_launch?(args)
      File.open(RESTART, 'wb') { |f| f.write("restart\n") }
      note(:restart, RuntimeError.new("the game asked to start again: #{args.inspect[0, 120]}"))
      true
    rescue Exception
      false
    end
  end
end

module Kernel
  [:system, :spawn, :exec].each do |m|
    next unless private_method_defined?(m) || method_defined?(m)
    orig = :"pokedaisy_restart_#{m}"
    next if private_method_defined?(orig) || method_defined?(orig)
    alias_method orig, m
    define_method(m) do |*a|
      if PokeDaisyCompanion.restart_instead(a)
        exit if m == :exec # exec never returns: the game closes, as it would have
        m == :system ? true : 0
      else
        send(orig, *a)
      end
    end
    send(:ruby2_keywords, m) if respond_to?(:ruby2_keywords, true) # options (exception: true) pass through as keywords
    private m
    module_function m rescue nil
  end
end

if defined?(Process) && Process.respond_to?(:spawn)
  class << Process
    alias_method :pokedaisy_restart_spawn, :spawn unless method_defined?(:pokedaisy_restart_spawn)
    def spawn(*a)
      PokeDaisyCompanion.restart_instead(a) ? 0 : pokedaisy_restart_spawn(*a)
    end
    send(:ruby2_keywords, :spawn) if respond_to?(:ruby2_keywords, true)
  end
end

if defined?(System) && System.respond_to?(:launch)
  class << System
    alias_method :pokedaisy_restart_launch, :launch unless method_defined?(:pokedaisy_restart_launch)
    def launch(*a)
      PokeDaisyCompanion.restart_instead(a) ? true : pokedaisy_restart_launch(*a)
    end
  end
end

# AUTOSAVE (SETTINGS > GAMEPLAY > AUTOSAVE; PokeDaisy sets POKEDAISY_PC_AUTOSAVE=1 while it's on). After each big
# moment of a run (a new badge, a new species caught, a trainer beaten, a new area, the Hall of Fame, ten minutes of
# play without a save) the game is saved a second time, by its own save code, to a file of its own beside the real
# save: <save>.autosave (Game.rxdata.autosave), with its summary in <save>.autosave.ini. The real save is never
# written here: Essentials v19 and later write with SaveData.save_to_file(<the autosave's path>); older ones run their
# own pbSave with only the file's name swapped (RTP.getSaveFileName / getSaveSlotPath answer the autosave's path for
# the real save's), and while either runs every other file write, rename or delete is refused, so a game whose save
# also touches other files (a backup rotation) has AUTOSAVE skipped for the play instead (the log says why). The game
# is only saved where it's safe: on the map (its scene updating), no event running, no message, not moving, not in a
# battle or a menu, settled 1.5 s. The rules are autosave_check's (linux/autosave.c), rule for rule, with the same
# times. The game's own saves are seen by the real save's file changing: each one clears what waits and writes
# <save>.saved.ini (the save's side of the question PokeDaisy asks at the start), as does the first moment on the map
# after the start. Nothing shows in the game; companion.json's "autosaved" counts them (PokeDaisy says AUTOSAVED).
module PokeDaisyAutosave
  ON = ENV['POKEDAISY_PC_AUTOSAVE'] == '1'
  NOW = ENV['POKEDAISY_PC_AUTOSAVE_NOW'].to_s # checks: one kept of that kind ("AREA") at the first settled moment
  SETTLE_MS = 1500
  GAP_MS = 30000
  AREA_GAP_MS = 120000
  PLAY_MS = 10 * 60 * 1000
  NONE = 0
  PLAYED = 1
  AREA = 2
  CAUGHT = 3
  TRAINER = 4
  BADGE = 5
  CHAMPION = 6
  KINDS = ['', 'PLAYED', 'AREA', 'CAUGHT', 'TRAINER', 'BADGE', 'CHAMPION']

  # A write the autosave's save would make somewhere else: the save stops there.
  class Blocked < Exception
  end

  # autosave_check and autosave_kept (linux/autosave.c). SEEN: :now (ms), :valid, :field, :battle, :trainer,
  # :party_alive, :badges / :caught (-1 not known), :mapsec (the area's key, nil not known), :place, :newest,
  # :champion, :saves (the game's own saves so far). check answers [kind, arg].
  class Watch
    attr_reader :pending

    def initialize
      @primed = false
      @pending = NONE
      @pendingArg = ''
    end

    def nz(now)
      now != 0 ? now : 1
    end

    def note(k, arg)
      return if k <= @pending # the bigger moment names the autosave (a badge over the area it was won in)
      @pending = k
      @pendingArg = arg.to_s
    end

    def check(s)
      now = s[:now]
      unless @primed
        return [NONE, ''] unless s[:valid]
        @primed = true
        @badges = s[:badges]
        @caught = s[:caught]
        @mapsec = s[:mapsec]
        @champion = s[:champion]
        @battle = s[:battle]
        @trainer = s[:battle] && s[:trainer]
        @saves = s[:saves]
        @pending = NONE
        @pendingArg = ''
        @lastAt = nz(now) # a new area just after the start waits its gap like any other
        @tickAt = now
        @playMs = 0
        @fieldSince = 0
        return [NONE, '']
      end
      if s[:saves] != @saves # the game saved: what waited is in the save now
        @saves = s[:saves]
        @pending = NONE
        @pendingArg = ''
        @playMs = 0
        @lastAt = nz(now)
      end
      if s[:valid]
        if s[:battle]
          @battle = true
          @trainer = @trainer || s[:trainer]
        elsif @battle
          note(TRAINER, '') if @trainer && s[:party_alive]
          @battle = @trainer = false
        end
        if s[:badges] >= 0
          note(BADGE, '') if @badges >= 0 && s[:badges] > @badges
          @badges = s[:badges]
        end
        if s[:caught] >= 0
          note(CAUGHT, s[:newest]) if @caught >= 0 && s[:caught] > @caught
          @caught = s[:caught]
        end
        note(CHAMPION, '') if s[:champion] && !@champion
        @champion = s[:champion]
        if !s[:battle] && s[:mapsec]
          note(AREA, s[:place]) if @mapsec && s[:mapsec] != @mapsec && !s[:place].to_s.empty?
          @mapsec = s[:mapsec]
        end
        unless s[:battle] # play time counts on the map and in its menus (a long pause counts a second at most)
          d = now - @tickAt
          @playMs += d > 1000 ? 1000 : d
        end
      end
      @tickAt = now
      note(PLAYED, '') if @playMs >= PLAY_MS
      @fieldSince = s[:field] && s[:valid] ? (@fieldSince != 0 ? @fieldSince : nz(now)) : 0
      return [NONE, ''] if @pending == NONE || @fieldSince == 0 || now - @fieldSince < SETTLE_MS
      gap = @pending == AREA ? AREA_GAP_MS : GAP_MS
      return [NONE, ''] if @lastAt != 0 && now - @lastAt < gap
      @lastAt = nz(now) # tried now: a write that fails is tried again a gap later
      [@pending, @pendingArg]
    end

    def kept(now)
      @pending = NONE
      @pendingArg = ''
      @playMs = 0
      @lastAt = nz(now)
    end
  end

  @watch = Watch.new
  @count = 0
  @saves = 0
  @failed = 0

  class << self
    attr_reader :count

    def log(text)
      PokeDaisyCompanion.log_line("autosave: #{text}")
    end

    # ---- where the game is ----
    def map_updated
      @mapAt = PokeDaisyCompanion.now
    end

    # Scene_Map#update marks each turn of the map's own loop (after it, so a menu or a message's loop inside it isn't
    # one). Looked at again every few seconds: a game that defines it anew gets it wrapped again.
    def hook_map
      @hookAt = PokeDaisyCompanion.now
      return unless defined?(::Scene_Map) && ::Scene_Map.is_a?(Class) && ::Scene_Map.method_defined?(:update)
      k = ::Scene_Map
      cur = (k.instance_method(:update) rescue nil)
      return if cur && @mapWrap && cur == @mapWrap
      @mapN = (@mapN || 0) + 1
      orig = :"pokedaisy_autosave_update_#{@mapN}"
      k.send(:alias_method, orig, :update)
      k.send(:define_method, :update) do |*a|
        r = send(orig, *a)
        PokeDaisyAutosave.map_updated
        r
      end
      @mapWrap = (k.instance_method(:update) rescue nil)
    end

    # The player stands free on the map: where the game's own save is safe and no cut scene is cut into.
    def free?
      return false unless defined?(::Scene_Map) && $scene.is_a?(::Scene_Map)
      return false unless @mapAt && PokeDaisyCompanion.now - @mapAt < 0.25
      return false if PokeDaisyCompanion.in_battle?
      if PokeDaisyCompanion.respond_to_global?(:pbMapInterpreterRunning?)
        return false if pbMapInterpreterRunning?
      elsif $game_system && $game_system.respond_to?(:map_interpreter)
        return false if $game_system.map_interpreter.running?
      end
      gt = $game_temp
      if gt
        [:message_window_showing, :player_transferring, :transition_processing, :in_menu, :menu_calling,
         :in_battle].each { |m| return false if gt.respond_to?(m) && gt.send(m) }
      end
      gp = $game_player
      return false unless gp
      [:moving?, :jumping?, :move_route_forcing].each { |m| return false if gp.respond_to?(m) && gp.send(m) }
      true
    rescue StandardError
      false
    end

    def trainer?(b)
      b.respond_to?(:trainerBattle?) ? b.trainerBattle? : (b.respond_to?(:opponent) && b.opponent ? true : false)
    rescue StandardError
      false
    end

    # After a battle: won by its decision (a loss heals the party at once), else a Pokemon of the party standing.
    def won?(party)
      b = @lastBattle
      if b && b.respond_to?(:decision)
        d = (b.decision rescue nil)
        return d == 1 if d.is_a?(Integer)
      end
      party.any? { |m| !PokeDaisyCompanion.egg?(m) && (m.hp.to_i rescue 0) > 0 }
    end

    def champion?
      g = $PokemonGlobal
      g && g.respond_to?(:hallOfFameLastNumber) && g.hallOfFameLastNumber.to_i > 0
    rescue StandardError
      false
    end

    def party_of(p)
      list = (p.respond_to?(:party) ? p.party : []) rescue []
      (list || []).compact
    end

    def mon_name(m)
      return 'EGG' if PokeDaisyCompanion.egg?(m)
      n = (m.name.to_s rescue '')
      n = PokeDaisyCompanion.species_name((m.species rescue nil)).to_s if n.empty?
      n.upcase
    end

    def seen(p, ms)
      s = { :now => ms, :valid => false, :field => false, :battle => false, :trainer => false,
            :party_alive => false, :badges => -1, :caught => -1, :mapsec => nil, :place => '', :newest => '',
            :champion => false, :saves => @saves }
      return s unless p
      party = party_of(p)
      return s if party.empty?
      s[:valid] = true
      battle = PokeDaisyCompanion.in_battle? ? true : false
      s[:battle] = battle
      b = PokeDaisyCompanion.battle
      if battle && b
        @lastBattle = b
        s[:trainer] = trainer?(b)
      end
      s[:party_alive] = won?(party)
      s[:badges] = PokeDaisyCompanion.badges(p).to_i
      dex = PokeDaisyCompanion.dex_counts(p)
      s[:caught] = dex ? dex[1].to_i : -1
      if $game_map && !battle
        name = PokeDaisyCompanion.map_name(($game_map.map_id rescue 0)).to_s
        unless name.empty?
          s[:mapsec] = name
          s[:place] = name.upcase
        end
      end
      s[:newest] = mon_name(party[-1]) unless PokeDaisyCompanion.egg?(party[-1])
      s[:champion] = champion?
      s[:field] = !battle && free?
      s
    end

    # ---- the files ----
    def same?(a, b)
      File.expand_path(a.to_s).tr('\\', '/').downcase == File.expand_path(b.to_s).tr('\\', '/').downcase
    rescue StandardError
      false
    end

    # The real save's date and size, nil when there's none.
    def stat(path)
      return nil unless path && File.file?(path)
      [File.mtime(path).to_f, File.size(path)]
    rescue StandardError
      nil
    end

    def one(v)
      v.to_s.gsub(/[\r\n]/, ' ')
    end

    # autosave_info_write's format (linux/autosave.c).
    def info_text(p, kind, arg, save_time, at)
      party = party_of(p)
      secs = PokeDaisyCompanion.play_seconds.to_i
      top = party.map { |m| PokeDaisyCompanion.egg?(m) ? 0 : (m.level.to_i rescue 0) }.max || 0
      dex = PokeDaisyCompanion.dex_counts(p)
      place = $game_map ? PokeDaisyCompanion.map_name(($game_map.map_id rescue 0)).to_s : ''
      lines = ["when=#{at}", "savetime=#{save_time}", "hours=#{secs / 3600}", "minutes=#{(secs / 60) % 60}",
               "badges=#{PokeDaisyCompanion.badges(p).to_i}", "party=#{party.size}", "toplevel=#{top}",
               "dex=#{dex ? dex[1].to_i : -1}", "champion=#{champion? ? 1 : 0}", "kind=#{KINDS[kind]}",
               "arg=#{one(arg)}", "trainer=#{one((p.name.to_s rescue '').upcase)}", "place=#{one(place.upcase)}",
               'boss=']
      party[0, 6].each_with_index do |m, i|
        lv = PokeDaisyCompanion.egg?(m) ? '' : "LV #{(m.level.to_i rescue 0)}"
        lines << "mon#{i}=#{one(mon_name(m))}\t#{lv}"
      end
      lines << 'declined=0'
      lines.join("\n") + "\n"
    end

    def put(path, text)
      tmp = path + '.tmp'
      File.open(tmp, 'wb') { |f| f.write(text) }
      replace(tmp, path)
    end

    def replace(tmp, path)
      File.rename(tmp, path)
    rescue StandardError
      File.delete(path) if File.exist?(path)
      File.rename(tmp, path)
    end

    # <save>.saved.ini: the save as the game wrote it, for the question at the start.
    def write_saved(real, p)
      st = stat(real)
      return unless st && p
      t = st[0].to_i
      put(real + '.saved.ini', info_text(p, NONE, '', t, t))
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      PokeDaisyCompanion.note(:autosave_saved, e)
    end

    def saved_time(real)
      text = File.open(real + '.saved.ini', 'rb') { |f| f.read }
      text =~ /^savetime=(-?\d+)/ ? $1.to_i : nil
    rescue StandardError
      nil
    end

    # ---- the guard: while the autosave is written, only its own file may be ----
    def writing?(mode)
      mode = mode[:mode] || mode['mode'] if mode.is_a?(Hash)
      if mode.is_a?(String)
        mode =~ /[wa+]/ ? true : false
      elsif mode.is_a?(Integer)
        (mode & (File::WRONLY | File::RDWR | File::APPEND | File::CREAT | File::TRUNC)) != 0
      else
        false
      end
    end

    def refuse(path)
      raise Blocked, "the game's save also writes #{File.basename(path.to_s)}"
    end

    def guard_open(a)
      return unless @allow
      return unless a[0].is_a?(String) && writing?(a[1])
      refuse(a[0]) unless same?(a[0], @allow)
    end

    def guard_paths(list)
      return unless @allow
      list.each { |x| refuse(x) if x.is_a?(String) && !same?(x, @allow) }
    end

    def guard_any(path)
      refuse(path) if @allow && !(path.is_a?(String) && same?(path, @allow))
    end

    def install_guard
      return if @guarded
      @guarded = true
      (class << File; self; end).class_eval do
        alias_method :pokedaisy_as_open, :open
        def open(*a, &b)
          PokeDaisyAutosave.guard_open(a)
          pokedaisy_as_open(*a, &b)
        end
        send(:ruby2_keywords, :open) if respond_to?(:ruby2_keywords, true)
        alias_method :pokedaisy_as_new, :new
        def new(*a, &b)
          PokeDaisyAutosave.guard_open(a)
          pokedaisy_as_new(*a, &b)
        end
        send(:ruby2_keywords, :new) if respond_to?(:ruby2_keywords, true)
        alias_method :pokedaisy_as_rename, :rename
        def rename(*a)
          PokeDaisyAutosave.guard_paths(a)
          pokedaisy_as_rename(*a)
        end
        alias_method :pokedaisy_as_delete, :delete
        def delete(*a)
          PokeDaisyAutosave.guard_paths(a)
          pokedaisy_as_delete(*a)
        end
        alias_method :pokedaisy_as_unlink, :unlink
        def unlink(*a)
          PokeDaisyAutosave.guard_paths(a)
          pokedaisy_as_unlink(*a)
        end
      end
      [:write, :binwrite].each do |m|
        next unless IO.respond_to?(m)
        (class << IO; self; end).class_eval do
          orig = :"pokedaisy_as_io_#{m}"
          alias_method orig, m
          define_method(m) do |*a|
            PokeDaisyAutosave.guard_any(a[0])
            send(orig, *a)
          end
          send(:ruby2_keywords, m) if respond_to?(:ruby2_keywords, true)
        end
      end
      if Kernel.private_method_defined?(:save_data) || Kernel.method_defined?(:save_data)
        Kernel.module_eval do
          alias_method :pokedaisy_as_save_data, :save_data
          define_method(:save_data) do |*a|
            PokeDaisyAutosave.guard_any(a[1])
            pokedaisy_as_save_data(*a)
          end
          private :save_data
        end
      end
    end

    # Older Essentials: the save's file name, swapped for the autosave's while its pbSave runs.
    def install_swap
      return if @swapped || !defined?(::RTP)
      @swapped = true
      sc = (class << ::RTP; self; end)
      [:getSaveFileName, :getSaveSlotPath].each do |m|
        next unless ::RTP.respond_to?(m)
        orig = :"pokedaisy_as_#{m}"
        next if sc.method_defined?(orig)
        sc.send(:alias_method, orig, m)
        sc.send(:define_method, m) { |*a| PokeDaisyAutosave.swap(send(orig, *a)) }
      end
    end

    def swap(path)
      @swap && path.is_a?(String) && same?(path, @swap[0]) ? @swap[1] : path
    end

    # The game's own save code, writing TMP (REAL's autosave's temporary file). How it was done, or nil.
    def write_with_game(real, tmp)
      install_guard
      if defined?(::SaveData) && ::SaveData.respond_to?(:save_to_file)
        @allow = tmp
        begin
          ::SaveData.save_to_file(tmp)
        ensure
          @allow = nil
        end
        'SaveData.save_to_file'
      elsif PokeDaisyCompanion.respond_to_global?(:pbSave) && defined?(::RTP) &&
            (::RTP.respond_to?(:getSaveFileName) || ::RTP.respond_to?(:getSaveSlotPath))
        install_swap
        count = ($game_system.save_count rescue nil)
        r = nil
        @allow = tmp
        @swap = [real, tmp]
        begin
          r = pbSave
        ensure
          @allow = nil
          @swap = nil
          # The save counts itself in the game too: put back, as only the autosave's file should hold it.
          ($game_system.save_count = count if count) rescue nil
        end
        r == false ? nil : 'pbSave'
      else
        @off = true
        log("off for this game: no save code it knows (no SaveData.save_to_file, no pbSave with RTP)")
        nil
      end
    end

    def keep(real, p, kind, arg)
      path = real + '.autosave'
      tmp = path + '.tmp'
      File.delete(tmp) if File.exist?(tmp)
      t = PokeDaisyCompanion.now
      how = write_with_game(real, tmp)
      head = File.file?(tmp) ? File.open(tmp, 'rb') { |f| f.read(2) } : nil
      unless how && head == "\004\010" # a Marshal dump
        log("not written (#{how ? 'not a save' : 'the save failed'})") unless @off
        return false
      end
      replace(tmp, path)
      st = stat(real)
      put(path + '.ini', info_text(p, kind, arg, st ? st[0].to_i : 0, Time.now.to_i))
      log("kept (#{KINDS[kind]}#{arg.to_s.empty? ? '' : " #{arg}"}) by #{how}, " \
          "#{((PokeDaisyCompanion.now - t) * 1000).round} ms, #{File.basename(path)}")
      true
    rescue Blocked => e
      @off = true
      log("off for this game: #{e.message} (its save code isn't only the save file's)")
      false
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      @failed += 1
      PokeDaisyCompanion.note(:autosave, e)
      if @failed >= 3
        @off = true
        log('off for this game: three autosaves failed')
      end
      false
    ensure
      File.delete(tmp) if tmp && File.exist?(tmp) rescue nil
    end

    # ---- each half second ----
    def tick
      return if @off
      t = PokeDaisyCompanion.now
      return if @at && t - @at < 0.5
      @at = t
      hook_map if !@mapWrap || t - (@hookAt || 0) >= 5.0
      ms = (t * 1000).to_i
      p = PokeDaisyCompanion.player
      real = PokeDaisyCompanion.save_file
      st = stat(real)
      if real != @realPath # another save (a slot picked): seen as it is now
        @realPath = real
        @realStat = st
      elsif st && st != @realStat # the game saved
        @realStat = st
        @saves += 1
        write_saved(real, p)
      end
      s = seen(p, ms)
      if s[:field] && s[:valid] && real && !@savedSeen # the first moment on the map: the save as it was loaded
        @savedSeen = true
        had = saved_time(real)
        write_saved(real, p) if st && (had.nil? || (had - st[0].to_i).abs > 2)
      end
      kind, arg = @watch.check(s)
      if !NOW.empty? && !@nowDone # checks: one kept of NOW's kind once settled
        @nowFree = s[:field] && s[:valid] ? (@nowFree || ms) : nil
        if @nowFree && ms - @nowFree >= SETTLE_MS
          @nowDone = true
          kind = KINDS.index(NOW) || BADGE
          kind = BADGE if kind == NONE
          arg = kind == AREA ? s[:place] : kind == CAUGHT ? s[:newest] : ''
        end
      end
      return if kind == NONE || !real || !p
      if keep(real, p, kind, arg)
        @watch.kept(ms)
        @count += 1
      end
    rescue Exception => e
      raise if e.is_a?(SystemExit) || e.is_a?(Interrupt)
      PokeDaisyCompanion.note(:autosave_tick, e)
    end
  end
end
