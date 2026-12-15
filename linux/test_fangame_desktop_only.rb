# The Android fan-game player's stand-ins for desktop-only native libraries
# (fangame/src/main/assets/patches/desktop_only.rb): `require 'discord'` that can't load gives a Discord that does
# nothing (Rejuvenation's first scripts), and any other require that fails still raises LoadError.
#   ruby test_fangame_desktop_only.rb <path to desktop_only.rb>

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

load File.expand_path(ARGV.fetch(0))

check('require discord', require('discord'), false)
check('Discord.connected?', Discord.connected?, false)
check('Discord.connect', Discord.connect('123'), nil)
check('Discord.update_activity', Discord.update_activity(details: 'x'), nil)
check('Discord.update', Discord.update, nil)
check('Discord.disconnect', Discord.disconnect, nil)
check('respond_to?', Discord.respond_to?(:update), true)
check('require discord.so', require('discord.so'), false)

raised = begin
  require 'ropeaway_no_such_library'
  false
rescue LoadError
  true
end
check('another missing library still raises', raised, true)
check('a real library still loads', require('set') || true, true)

if $fails.zero?
  puts 'desktop only: OK'
else
  exit 1
end
