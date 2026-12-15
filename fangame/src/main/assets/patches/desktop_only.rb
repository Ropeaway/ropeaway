# encoding: utf-8
# Ropeaway: stand-ins for a fan game's desktop-only native libraries on Android.
# Some games load a library built for Windows or Linux, which Android can't load: Rejuvenation's first scripts
# `require 'discord'` (its gems/discord.so, Discord's "now playing" status) and stopped at once with "dlopen failed".
# When such a require fails, a stand-in that does nothing takes its place, so the game plays on without it. Any other
# require that fails still fails as before.
module RopeawayDesktopOnly
  # Discord's status: never connected, every call does nothing.
  def self.discord
    return if Object.const_defined?(:Discord)
    Object.const_set(:Discord, Module.new do
      def self.connected?(*)
        false
      end

      def self.method_missing(*)
        nil
      end

      def self.respond_to_missing?(*)
        true
      end
    end)
  end

  STANDINS = { 'discord' => :discord }.freeze unless const_defined?(:STANDINS)

  # The stand-in for [name] (as given to require), made; false when there's none.
  def self.stand_in(name)
    which = STANDINS[File.basename(name.to_s, '.*')]
    return false unless which
    send(which)
    true
  end
end

module Kernel
  prepend(Module.new do
    def require(name)
      super
    rescue LoadError
      raise unless RopeawayDesktopOnly.stand_in(name)
      false
    end
  end)
end
