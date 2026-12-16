# encoding: utf-8
# Ropeaway: a fan game on Android always fills the screen.
# Pokemon Essentials (v19 and later) sizes its own window from the game's screen size option when it starts:
# Graphics.fullscreen = false, then Graphics.scale = 1.0 (or 0.5, 1.5, ...) and Graphics.center. On a PC that makes a
# window; on Android the picture stays full screen but mkxp-z draws the game at that window's size in the bottom-left
# corner (a 512x384 game in a 512x384 box of a 1920x1080 screen). Here the player keeps its own size: leaving full
# screen, scaling and moving the window do nothing.
#
# Graphics.resize_screen still sets the game's own picture size, and then lays the picture out again. mkxp-z fits the
# picture in its window (the game's shape, centred) only when the window changes size; on a PC resize_screen resizes
# the window too, but on Android the window is the game's whole surface and stays as it is. So a game resized to
# another shape (the companion's WIDE VIEW, a zoom step) was drawn in the box of its first shape: 4:3 in the middle of
# the screen, the wider picture squeezed into it. Setting fixed_aspect_ratio again (to the value it has) has the player
# fit the picture to the new size, as a window resize would.
module RopeawayAndroidScreen
  def self.keep(name)
    return unless Graphics.respond_to?(name)
    Graphics.singleton_class.send(:define_method, name) { |*_args| nil }
  end

  def self.refit_after_resize
    return unless Graphics.respond_to?(:resize_screen) && Graphics.respond_to?(:fixed_aspect_ratio) &&
                  Graphics.respond_to?(:fixed_aspect_ratio=)
    resize = Graphics.method(:resize_screen)
    Graphics.singleton_class.send(:define_method, :resize_screen) do |*args|
      done = resize.call(*args)
      begin
        Graphics.fixed_aspect_ratio = Graphics.fixed_aspect_ratio
      rescue StandardError
        nil
      end
      done
    end
  end
end

if defined?(Graphics)
  if Graphics.respond_to?(:fullscreen=)
    Graphics.singleton_class.send(:define_method, :fullscreen=) { |_on| true }
  end
  RopeawayAndroidScreen.keep(:scale=)
  RopeawayAndroidScreen.keep(:resize_window)
  RopeawayAndroidScreen.keep(:center)
  RopeawayAndroidScreen.refit_after_resize
end
