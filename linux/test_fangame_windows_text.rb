# The Android fan-game player's Windows text mode (fangame/src/main/assets/patches/windows_text.rb): a text read
# turns CRLF into LF as Ruby on Windows does, so a script list split on "\n" (Reborn, Rejuvenation and Desolation's
# loader) has no "\r" left; binary reads, reads of a length and writes stay as they are.
#   ruby test_fangame_windows_text.rb <path to windows_text.rb>
require 'tmpdir'

load ARGV.fetch(0)

$fails = 0
def check(what, got, want)
  return if got == want
  $fails += 1
  puts "FAIL #{what}: #{got.inspect}, expected #{want.inspect}"
end

Dir.mktmpdir do |dir|
  list = File.join(dir, '!script_order.csv')
  File.binwrite(list, "@Game\r\nSettings\r\nMain\r\n")
  names = %w[@Game Settings Main]

  # The loader's own way: File.open(..., 'r') { |f| f.read.split("\n") }
  check('File.open r', File.open(list, 'r') { |f| f.read.split("\n") }, names)
  check('File.open', File.open(list) { |f| f.read.split("\n") }, names)
  check('File.open mode:', File.open(list, mode: 'r') { |f| f.read.split("\n") }, names)
  check('File.open r:utf-8', File.open(list, 'r:utf-8') { |f| f.read.split("\n") }, names)
  f = File.new(list)
  check('File.new', f.read.split("\n"), names)
  f.close
  check('Kernel#open', open(list) { |f| f.readlines.map(&:chomp) }, names)
  check('File.read', File.read(list).split("\n"), names)
  check('File.read encoding:', File.read(list, encoding: 'utf-8').split("\n"), names)
  check('File.readlines', File.readlines(list).map { |l| l.chomp("\n") }, names)
  check('File.readlines chomp:', File.readlines(list, chomp: true), names)
  lines = []
  File.foreach(list) { |l| lines << l.chomp("\n") }
  check('File.foreach', lines, names)

  # Left alone: binary, a length, an option of the game's own, and writes.
  check('File.open rb', File.open(list, 'rb') { |f| f.read }, "@Game\r\nSettings\r\nMain\r\n")
  check('File.binread', File.binread(list), "@Game\r\nSettings\r\nMain\r\n")
  check('File.read mode: rb', File.read(list, mode: 'rb'), "@Game\r\nSettings\r\nMain\r\n")
  check('File.read length', File.read(list, 7), "@Game\r\n")
  out = File.join(dir, 'out.txt')
  File.open(out, 'wb') { |f| f.write("a\r\nb\n") }
  check('write wb', File.binread(out), "a\r\nb\n")
  File.open(out, 'r+b') { |f| f.write('x') }
  check('write r+b', File.binread(out), "x\r\nb\n")
end

if $fails.zero?
  puts 'windows text mode: OK'
else
  exit 1
end
