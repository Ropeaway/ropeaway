# encoding: utf-8
# Ropeaway: Windows text mode for fan games on Android.
# Fan games are made on Windows, where Ruby reads a file opened for text ("r") with its line ends turned from CRLF
# into LF. On Android nothing turns them, so a game that reads a list of its own scripts and splits it on "\n" (the
# script loader of Reborn, Rejuvenation and Desolation reads Data/!script_order.csv that way) gets names ending in
# "\r" and stops with "No such file or directory". This reads text the way Windows does: a file opened only for
# reading, in text mode, with no newline option of its own, gets universal_newline. Binary reads ("rb", or a
# length) and every write are left alone.
module RopeawayWindowsText
  OPTIONS = %i[universal_newline newline crlf_newline cr_newline lf_newline binmode textmode].freeze

  # The open options with universal_newline added when [mode] (or opts[:mode]) reads text only.
  def self.text(mode, opts)
    return opts if OPTIONS.any? { |k| opts.key?(k) }
    mode = opts[:mode] if mode.nil?
    mode = 'r' if mode.nil?
    return opts unless mode.is_a?(String)
    flags = mode.split(':', 2)[0]
    return opts unless flags == 'r' || flags == 'rt'
    opts.merge(universal_newline: true)
  end

  def self.path?(x)
    x.is_a?(String) || x.respond_to?(:to_path)
  end
end

class File
  # File.open, File.new and Kernel#open of a path all come through here.
  prepend(Module.new do
    def initialize(*args, **opts, &blk)
      opts = RopeawayWindowsText.text(args[1], opts) if RopeawayWindowsText.path?(args[0])
      super(*args, **opts, &blk)
    end
  end)
end

class << IO
  prepend(Module.new do
    def read(name, *rest, **opts)
      # A length reads bytes, as on Windows.
      opts = RopeawayWindowsText.text(nil, opts) if RopeawayWindowsText.path?(name) && rest.empty?
      super(name, *rest, **opts)
    end

    def readlines(name, *rest, **opts)
      opts = RopeawayWindowsText.text(nil, opts) if RopeawayWindowsText.path?(name)
      super(name, *rest, **opts)
    end

    def foreach(name, *rest, **opts, &blk)
      opts = RopeawayWindowsText.text(nil, opts) if RopeawayWindowsText.path?(name)
      super(name, *rest, **opts, &blk)
    end
  end)
end
