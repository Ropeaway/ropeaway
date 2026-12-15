# encoding: utf-8
# Ropeaway: Rejuvenation's own updater reports "up to date" on Android, and never downloads or rewrites anything.
# Its main menu's first line checks the game's site, and picking "Updates: New patch ..." downloaded patch.zip, unpacked
# it over the game's own Scripts folder, then closed the player (exit!), so the game had to be started again, already
# changed. Here the updater answers "Up to date" without going online, and its download and install steps do nothing,
# so the game goes on. Nothing in the game's folder is changed: the game's own Updater class is only answered for, the
# way a stand-in would be. Only Rejuvenation (its scripts' Scripts/Rejuv/Bootstrap.rb) gets this; any other game is
# left as it is. Updates come from installing a newer copy of the game.
module RopeawayGameUpdater
  # The games that get the stand-in, by a file only they ship (relative to the game's folder).
  GAMES = ['Scripts/Rejuv/Bootstrap.rb'].freeze unless const_defined?(:GAMES)

  # True when the game in [root] (the player starts in the game's folder) is one of GAMES.
  def self.wanted?(root = Dir.pwd)
    GAMES.any? { |f| File.file?(File.join(root, f)) }
  end

  # Answers for the game's Updater class methods: always up to date, never online, never installing.
  module UpToDate
    # The check for a newer version (run in a thread at start): nothing to fetch.
    def initializeAvailableVersion(*, **)
      nil
    end

    def getRemoteVersions(*, **)
      nil
    end

    def getVersionStatusInternal
      :UpToDate
    end

    def getAvailableVersion
      Object.const_defined?(:GAME_VERSION) ? Object.const_get(:GAME_VERSION) : nil
    end

    def getAvailableLatest
      nil
    end

    def getAvailableEngineVersion
      nil
    end

    def isEngineUpdateAvailable
      false
    end

    # The installing steps: offered nothing, they install nothing (and never close the player).
    def handlePatchUpdate(*)
      false
    end

    def handleEngineUpdate(*)
      false
    end

    def handleMajorUpdate(*)
      false
    end

    def downloadPatch(*)
      false
    end

    def applyPatch(*)
      nil
    end

    def updateGameEngine(*)
      nil
    end
  end

  # The game's Updater class (made now when the game's scripts haven't yet; theirs then reopens it) answered by
  # UpToDate, whose methods come before the game's own.
  def self.install
    klass = Object.const_defined?(:Updater) ? Object.const_get(:Updater) : Object.const_set(:Updater, Class.new)
    klass.singleton_class.prepend(UpToDate) unless klass.singleton_class.ancestors.include?(UpToDate)
    klass
  end
end

RopeawayGameUpdater.install if RopeawayGameUpdater.wanted?
