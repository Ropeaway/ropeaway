# The Android fan-game player answers for Rejuvenation's own updater (fangame/src/main/assets/patches/game_updater.rb):
# with the game's scripts loaded after it (as on the device), the main menu's line reads "up to date", the check goes
# nowhere, and the install steps neither download nor close the player. A game that isn't Rejuvenation is left alone.
#   ruby test_fangame_game_updater.rb <path to game_updater.rb>
require 'tmpdir'
require 'fileutils'

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

# The parts of the game's Scripts/Updater.rb that matter here: a newer patch on the server, a check that goes online,
# and an install that rewrites the game and calls exit!.
GAME_UPDATER = <<~'RUBY'.freeze
  GAME_VERSION = '14.0.28' unless defined?(GAME_VERSION)
  class Updater
    @@available_version = nil
    @@log = ""

    def self.shouldUseBuiltInUpdater?
      return GAME_VERSION != 'dev'
    end

    def self.log(message)
      @@log += message + "\n"
    end

    def self.initializeAvailableVersion(timeout: true)
      self.log 'GAME_VERSION = ' + GAME_VERSION.inspect
      raise 'went online'
    end

    def self.getAvailableVersion
      return @@available_version
    end

    def self.getVersionStatus
      status = self.getVersionStatusInternal
      self.log 'Detected version status ' + status.inspect
      return status
    end

    def self.getVersionStatusInternal
      return :PatchUpdate
    end

    def self.handlePatchUpdate(prompt = false)
      $rewrote = true
      exit!
    end

    def self.handleEngineUpdate(prompt = false)
      exit!
    end

    def self.updateDetails
      case self.getVersionStatus
        when :PatchUpdate
          self.handlePatchUpdate
        when :EngineUpdate
          self.handleEngineUpdate
        when :UpToDate
          'Your game is up to date.'
      end
    end
  end
  # The check runs in a thread as the file loads.
  $updaterThread = Thread.new { Updater.initializeAvailableVersion(timeout: false) }
RUBY

patch = File.expand_path(ARGV.fetch(0))
Dir.mktmpdir do |root|
  other = File.join(root, 'Reborn')
  FileUtils.mkdir_p(File.join(other, 'Scripts', 'Reborn'))
  Dir.chdir(other) { load patch }
  check('another game: not wanted', RopeawayGameUpdater.wanted?(other), false)
  check('another game: no Updater made', Object.const_defined?(:Updater), false)

  game = File.join(root, 'Rejuvenation')
  FileUtils.mkdir_p(File.join(game, 'Scripts', 'Rejuv'))
  File.write(File.join(game, 'Scripts', 'Rejuv', 'Bootstrap.rb'), "Rejuv = true\n")
  check('Rejuvenation: wanted', RopeawayGameUpdater.wanted?(game), true)
  Dir.chdir(game) { load patch }
  Dir.chdir(game) { load patch }
  check('Updater made before the game', Object.const_defined?(:Updater), true)

  # The game's scripts, loaded after the preload as on the device, reopen the same class.
  Dir.chdir(game) { eval(GAME_UPDATER, TOPLEVEL_BINDING, 'Scripts/Updater.rb') }
  check('the check finished without going online', $updaterThread.value, nil)
  check('menu line', Updater.getVersionStatus, :UpToDate)
  check('the game still logs', Updater.class_variable_get(:@@log).include?('Detected version status :UpToDate'), true)
  check('picking the line', Updater.updateDetails, 'Your game is up to date.')
  check('version shown', Updater.getAvailableVersion, '14.0.28')
  check('patch install', Updater.handlePatchUpdate(true), false)
  check('engine install', Updater.handleEngineUpdate(true), false)
  check('nothing rewritten', $rewrote, nil)
  check('the game\'s other methods stay', Updater.shouldUseBuiltInUpdater?, true)
  check('answered once', Updater.singleton_class.ancestors.count(RopeawayGameUpdater::UpToDate), 1)
end

if $fails.zero?
  puts 'game updater: OK'
else
  exit 1
end
