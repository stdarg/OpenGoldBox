# For a check that runs with RenderingServer.render_loop_enabled off, because
# drawing every frame of a fight takes most of its time.


# Draws one frame, returns it, and leaves the render loop off again.
static func picture(viewport: Viewport) -> Image:
	RenderingServer.render_loop_enabled = true
	RenderingServer.force_draw(false)
	var image := viewport.get_texture().get_image()
	RenderingServer.render_loop_enabled = false
	return image
