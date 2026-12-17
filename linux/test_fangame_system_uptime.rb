# The Android fan-game player's clocks (fangame/src/main/assets/patches/system_uptime.rb): the player gives whole
# microseconds; System.uptime becomes seconds, Graphics.delta becomes seconds for Essentials v21 (no delta_s of its
# own) and stays microseconds once a v19/v20 game defines Graphics.delta_s, System.delta stays microseconds (v19/v20
# wait on it), Essentials v21's frame check (a delta over 0.25 is skipped) passes for a normal frame, a player that
# already gives seconds is left alone, and loading it twice changes nothing.
#   ruby test_fangame_system_uptime.rb <path to system_uptime.rb>

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

# The Android player: System.uptime and System.delta, and Graphics.delta, whole microseconds.
module System
  @now = 12_000_000
  class << self
    attr_accessor :now

    def delta
      @now
    end

    def uptime
      @now
    end
  end
end

module Graphics
  def self.delta
    16_667
  end
end

load File.expand_path(ARGV.fetch(0))

check('uptime is seconds', System.uptime, 12.0)
check('uptime is a Float', System.uptime.class, Float)
check('System.delta stays microseconds', System.delta, 12_000_000)
check('Graphics.delta is seconds (v21)', Graphics.delta, 0.016667)

# Essentials v21's Game_Character#update: a frame 1/60 s later is not skipped.
last = System.uptime
System.now += 16_667
delta_t = System.uptime - last
check('a frame is under 0.25 s', delta_t > 0.25, false)
check('a frame is about 1/60 s', (delta_t - 1.0 / 60).abs < 0.001, true)

# Essentials v19/v20: half a second waited on System.delta, as their own scripts do.
t = System.delta
System.now += 500_000
check('v20 half-second wait ends', (System.delta - t) >= 500_000, true)

load File.expand_path(ARGV.fetch(0))
check('a second load changes nothing', System.uptime, 12.516667)
check('Graphics.delta once', Graphics.delta, 0.016667)

# Essentials v19/v20's MKXP_Compatibility: Graphics.delta_s turns microseconds into seconds itself.
module Graphics
  def self.delta_s
    delta.to_f / 1_000_000
  end
end
check('Graphics.delta microseconds with delta_s', Graphics.delta, 16_667)
check('Graphics.delta_s seconds', Graphics.delta_s, 0.016667)

# A player that already gives seconds (the desktop's mkxp-z).
desktop = Module.new do
  def self.uptime
    3.5
  end
end
desktop_graphics = Module.new do
  def self.delta
    0.016
  end
end
check('seconds left alone', RopeawaySystemUptime.apply(desktop, desktop_graphics), false)
check('desktop uptime', desktop.uptime, 3.5)
check('desktop Graphics.delta', desktop_graphics.delta, 0.016)

# A player with no uptime at all.
check('no uptime left alone', RopeawaySystemUptime.apply(Module.new), false)

# Essentials v21's play time (Game_Stats#play_time) adds the System.uptime since its last refresh to the time the save
# holds, and never works it out again: a save from the PC with 5 minutes on it gains a second over 60 frames (it gained
# a million before), and the time already in the save is kept as it is.
System.now = 50_000_000
play_time = 300.0
last = System.uptime
60.times do
  System.now += 16_667
  now = System.uptime
  play_time += now - last
  last = now
end
check('play time gains about a second', (play_time - 301.0).abs < 0.01, true)

if $fails.zero?
  puts 'system uptime: OK'
else
  exit 1
end
