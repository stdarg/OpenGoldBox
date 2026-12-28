extends Node

# The autoload exits after the scene. Godot pauses players on tree exit and
# normally stops them only on deletion, just as the audio driver shuts down.
func _exit_tree() -> void:
    for player: AudioStreamPlayer in get_tree().root.find_children("*", "AudioStreamPlayer", true, false):
        player.stop()

    # Godot 4.7 retires stopped playbacks in the next mix, including sounds
    # whose player was already freed. Bus effects run after that step. Watch
    # the frame counter only, with a bound in case the device has stalled. A busy
    # machine can keep the audio thread waiting far longer than one mix lasts.
    var mixed := AudioEffectCapture.new()
    var index := AudioServer.get_bus_effect_count(0)
    AudioServer.add_bus_effect(0, mixed)
    var deadline := Time.get_ticks_msec() + 5000
    while mixed.get_pushed_frames() == 0 and Time.get_ticks_msec() < deadline:
        OS.delay_msec(1)
    AudioServer.remove_bus_effect(0, index)
