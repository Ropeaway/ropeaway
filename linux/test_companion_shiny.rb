# SHINY ODDS in fan games (pc_companion.rb's shiny_roll), run by ctest when a ruby is found: the asks file's shiny=<N>
# makes about one new wild Pokemon in N shiny, through the game's own hook for a new wild one. An Essentials v20 / v21
# game (EventHandlers, Pokemon#shiny=, 1 in 4096 of its own), a v15 to v19 one (Events.onWildPokemonCreate, makeShiny),
# a Reborn style one with neither (pbGenerateWildPokemon wrapped, and again when the game defines it anew), and the
# game's own odds kept when shiny=0. Each runs in a process of its own.
# Usage: ruby test_companion_shiny.rb pc_companion.rb [new|old|wrap]
require 'rbconfig'
require 'tmpdir'

unless ARGV[1]
  ok = %w[new old wrap].all? { |k| system(RbConfig.ruby, __FILE__, ARGV[0], k) }
  exit(ok ? 0 : 1)
end

KIND = ARGV[1]
dir = Dir.mktmpdir('pd_shiny')
ASKS = File.join(dir, 'commands.txt')
ENV['POKEDAISY_PC_CMD'] = ASKS
ENV['POKEDAISY_PC_LOG'] = File.join(dir, 'companion.log')
%w[POKEDAISY_PC_OUT POKEDAISY_PC_BOOK POKEDAISY_PC_PAD].each { |k| ENV.delete(k) }
module Graphics
  def self.frame_count; 0; end
  def self.frame_rate; 40; end
  def self.update; end
end
module Input
  C = 13; B = 12; A = 11; DOWN = 2; UP = 8; LEFT = 4; RIGHT = 6
  def self.update; end
end

# The game's Pokemon: shiny by its own roll at the game's odds, or an egg now and then.
class Mon
  attr_reader :species
  def initialize(species, own, egg = false)
    @species = species
    @own = own
    @egg = egg
  end
  def egg?; @egg; end
end
if KIND == 'new'
  module Settings
    SHINY_POKEMON_CHANCE = 16
  end
  class Mon
    attr_writer :shiny
    def shiny?; @shiny.nil? ? @own : @shiny; end
  end
  module EventHandlers
    @h = {}
    def self.add(event, key, prc); (@h[event] ||= {})[key] = prc; end
    def self.trigger(event, *args); (@h[event] || {}).each_value { |p| p.call(*args) }; end
  end
  def pbGenerateWildPokemon(species, level, own = false, egg = false)
    pk = Mon.new(species, own, egg)
    EventHandlers.trigger(:on_wild_pokemon_created, pk)
    pk
  end
else
  SHINYPOKEMONCHANCE = 8
  class Mon
    def makeShiny; @shinyflag = true; end
    def isShiny?; @shinyflag.nil? ? @own : @shinyflag; end
  end
  if KIND == 'old'
    class Event
      def initialize; @callbacks = []; end
      def +(m); @callbacks.push(m); self; end
      def trigger(*arg); arglist = arg[1, arg.length]; @callbacks.each { |c| c.call(arg[0], arglist) }; end
    end
    class Events
      @@OnWildPokemonCreate = Event.new
      def self.onWildPokemonCreate; @@OnWildPokemonCreate; end
      def self.onWildPokemonCreate=(v); @@OnWildPokemonCreate = v; end
    end
  end
  def pbGenerateWildPokemon(species, level, own = false, egg = false)
    pk = Mon.new(species, own, egg)
    Events.onWildPokemonCreate.trigger(nil, pk) if KIND == 'old'
    pk
  end
end

src = File.read(ARGV[0])
eval(src.sub(/\nPokeDaisyCompanion\.\w+.*\z/m, "\n"), TOPLEVEL_BINDING) rescue (puts "load: #{$!}")
C = PokeDaisyCompanion
ok = true
check = lambda do |name, got, want|
  good = want.is_a?(Range) ? want.include?(got) : got == want
  puts "#{KIND} #{name}: #{got.inspect}#{good ? '' : " (wanted #{want.inspect})"}"
  ok &&= good
end
$stamp = Time.now - 100
def ask(odds)
  File.open(ASKS, 'wb') { |f| f.write("ff=1\ninstant_text=0\nzoom=0\nshiny=#{odds}\n") }
  $stamp += 1
  File.utime($stamp, $stamp, ASKS)
  PokeDaisyCompanion.read_commands
end
def meet(n, egg = false)
  (1..n).count { pbGenerateWildPokemon(:RATTO, 5, false, egg).send(KIND == 'new' ? :shiny? : :isShiny?) }
end

srand(7)
C.hook_shiny
want = { 'new' => :handlers, 'old' => :events, 'wrap' => :wrap }[KIND]
check.call('hooked', C.instance_variable_get(:@shinyHook), want)

ask(0)
check.call('shiny=0: the game\'s own odds', meet(4000), 0)
ask(128)
check.call('odds read', C.shinyOdds, 128)
# 1 in 128 of 25600: 200 on average; the range is about four deviations either side.
check.call('1 in 128', meet(25600), 145..255)
check.call('eggs never', meet(2000, true), 0)
own = pbGenerateWildPokemon(:RATTO, 5, true)
check.call('one shiny by itself stays so', own.send(KIND == 'new' ? :shiny? : :isShiny?), true)
if KIND == 'new'
  # The game's own 1 in 4096 is as good as 1 in 4096: nothing is made shiny.
  ask(4096)
  check.call('as good as the game\'s', meet(8000), 0)
end
if KIND == 'wrap'
  # A later script of the game's defines it again, over the wrapper: wrapped again at the next look.
  def pbGenerateWildPokemon(species, level, own = false, egg = false)
    Mon.new(species, own, egg)
  end
  C.hook_shiny
  ask(1)
  check.call('defined anew, wrapped again', meet(50), 50)
  C.hook_shiny
  check.call('wrapped once each time', Object.private_instance_methods.map { |m| m.to_s }.grep(/pokedaisy_wild_/).size, 2)
end
log = File.read(ENV['POKEDAISY_PC_LOG']) rescue ''
check.call('the log says it', log.include?('shiny: '), true)
exit(ok ? 0 : 1)
