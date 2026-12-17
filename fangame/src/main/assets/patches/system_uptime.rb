# encoding: utf-8
# Ropeaway: the player's clocks in the units each Essentials expects.
# The Android player (an older mkxp-z) answers System.uptime, System.delta and Graphics.delta in whole microseconds.
# Essentials v21 is written for the newer desktop player, where System.uptime and Graphics.delta are seconds (a
# Float): it times nearly everything with them, and its Game_Character#update skips any frame more than 0.25 apart
# ("was in a menu"), so with microseconds every frame was skipped: nobody on the map ever moved (Eon Guardians,
# Indigo), waits ended at once and the play time ran a million times too fast.
# Essentials v19 and v20 are written for the older player, as this one is: they wait on System.delta in microseconds
# and turn Graphics.delta into seconds themselves (their Graphics.delta_s). So:
#   System.uptime  seconds (nothing reads it in microseconds; the older player had none)
#   System.delta   left in microseconds
#   Graphics.delta seconds, unless the game has its own Graphics.delta_s (v19 and v20), which wants microseconds
# A player whose System.uptime already gives a Float is left alone.
module RopeawaySystemUptime
  PER_SECOND = 1_000_000.0 unless const_defined?(:PER_SECOND)

  # True when [system]'s uptime is the whole-microsecond one (an Integer).
  def self.needed?(system)
    system.respond_to?(:uptime) && system.uptime.is_a?(Integer)
  end

  # Makes [mod].[name] return seconds (a Float) from its microseconds, once; while [unless_own] is a method [mod] has,
  # it keeps returning microseconds. False when there's nothing to change.
  def self.in_seconds(mod, name, unless_own = nil)
    return false unless mod.respond_to?(name)
    single = mod.singleton_class
    micros = :"ropeaway_#{name}_micros"
    return false if single.method_defined?(micros)
    single.send(:alias_method, micros, name)
    single.send(:define_method, name) do
      value = send(micros)
      unless_own && respond_to?(unless_own) ? value : value / PER_SECOND
    end
    true
  end

  # [system].uptime, and [graphics].delta for games without their own delta_s, in seconds when [system]'s uptime is
  # in microseconds.
  def self.apply(system, graphics = nil)
    return false unless needed?(system)
    changed = in_seconds(system, :uptime)
    in_seconds(graphics, :delta, :delta_s) if graphics
    changed
  end
end

if defined?(System) && System.is_a?(Module)
  RopeawaySystemUptime.apply(System, defined?(Graphics) && Graphics.is_a?(Module) ? Graphics : nil)
end
