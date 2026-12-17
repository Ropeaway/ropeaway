# The Android fan-game player's preloads (fangame/src/main/java/com/hatkid/mkxpz/MainActivity.java): every script in
# fangame/src/main/assets/patches is copied out and put on the player's preload list, the ones every game needs on
# every start (not only when the game analysis asks for them), each before the game's saves script and the companion.
# Checked on the source, so it runs without an Android build.
#   ruby test_fangame_preloads.rb <path to MainActivity.java> <path to the patches folder>

$fails = 0
def check(what, ok)
  return if ok
  $fails += 1
  puts "FAIL #{what}"
end

java = File.read(ARGV.fetch(0), encoding: 'utf-8')
patches = Dir.children(ARGV.fetch(1)).select { |f| f.end_with?('.rb') }.sort
check('patches found', !patches.empty?)

# Only where the game analysis lists them (GameAnalyzer's "patches").
ON_REQUEST = %w[win32api.rb ruby18.rb].freeze
# On every start.
ALWAYS = %w[fan_error.rb windows_text.rb system_uptime.rb android_screen.rb game_stdlib.rb desktop_only.rb
            game_updater.rb].freeze

check("every patch is known (#{patches - ON_REQUEST - ALWAYS})", (patches - ON_REQUEST - ALWAYS).empty?)

body = java[/JSONArray preload = new JSONArray\(\);(.*?)conf\.put\("preloadScript"/m, 1] ||
       java[/JSONArray preload = new JSONArray\(\);(.*)/m, 1]
check('the preload list is built', body)
body ||= ''
saves_at = body.index('writeSaveDirScript(') || body.length
gated = body.scan(/if \(mAnalysis != null[^\n]*\n(?:[^\n]*\n){0,4}/).join

patches.each do |name|
  extract = body.index(%(extractAsset("patches/#{name}", "patch_#{name}")))
  check("#{name} is copied out for the player", extract)
  next unless extract

  var = body[extract - 40, 40][/File (\w+) = \z/, 1]
  check("#{name} goes into a variable", var)
  next unless var

  put = body.index("preload.put(#{var}.getAbsolutePath())", extract)
  check("#{name} is put on the preload list", put)
  check("#{name} runs before the saves script and the companion", put && put < saves_at)
  in_gate = gated.include?(%("patches/#{name}"))
  check("#{name} #{ALWAYS.include?(name) ? 'on every start' : 'only when asked for'}", in_gate == ON_REQUEST.include?(name))
end

if $fails.zero?
  puts 'fan game preloads: OK'
else
  exit 1
end
