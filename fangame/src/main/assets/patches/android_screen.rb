# encoding: utf-8
# Ropeaway: a fan game on Android always fills the screen.
# Pokemon Essentials (v19 and later) sizes its own window from the game's screen size option when it starts:
# Graphics.fullscreen = false, then Graphics.scale = 1.0 (or 0.5, 1.5, ...) and Graphics.center. On a PC that makes a
# window; on Android the picture stays full screen but mkxp-z draws the game at that window's size in the bottom-left
# corner (a 512x384 game in a 512x384 box of a 1920x1080 screen). Here the player keeps its own size: leaving full
# screen, scaling and moving the window do nothing. Graphics.resize_screen (the game's own picture size) is untouched.
module RopeawayAndroidScreen
  def self.keep(name)
    return unless Graphics.respond_to?(name)
    Graphics.singleton_class.send(:define_method, name) { |*_args| nil }
  end
end

if defined?(Graphics)
  if Graphics.respond_to?(:fullscreen=)
    Graphics.singleton_class.send(:define_method, :fullscreen=) { |_on| true }
  end
  RopeawayAndroidScreen.keep(:scale=)
  RopeawayAndroidScreen.keep(:resize_window)
  RopeawayAndroidScreen.keep(:center)
end
