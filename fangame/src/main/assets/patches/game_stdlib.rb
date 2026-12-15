# encoding: utf-8
# Ropeaway: a fan game's own Ruby library finds its rbconfig on Android.
# Games on Reborn's engine (Reborn, Rejuvenation, Desolation) ship Ruby's standard library in stdlib/ and put the
# folder with rbconfig.rb on the load path for Windows (stdlib/x64-mingw32), Linux (stdlib/x86_64-linux) or macOS
# only. On Android none of those match, so `gem 'rubygems'` (Reborn loads it at start) stopped with "cannot load such
# file -- rbconfig". This adds the game's own rbconfig folder, the Linux one first, after everything else on the load
# path, so it's only used for what nothing else has.
module RopeawayGameStdlib
  DIRS = %w[stdlib/x86_64-linux stdlib/aarch64-linux stdlib/x64-mingw32].freeze unless const_defined?(:DIRS)

  # The first of [dirs] under [root] that holds rbconfig.rb, or nil.
  def self.rbconfig_dir(root = Dir.pwd, dirs = DIRS)
    dirs.map { |d| File.join(root, d) }.find { |d| File.file?(File.join(d, 'rbconfig.rb')) }
  end
end

if (dir = RopeawayGameStdlib.rbconfig_dir)
  $LOAD_PATH.push(dir) unless $LOAD_PATH.include?(dir)
end
