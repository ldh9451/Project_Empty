extends Label

const INK := Color("20172f")
const GOLD := Color("f8c979")
const EMBER := Color("f15a3f")
const LIGHT := Color("ffe5a2")

var fraction := 1.0
var channeling := false

func set_vitality(value: float, warning: bool) -> void:
    if fraction != value or channeling != warning:
        fraction = clampf(value, 0.0, 1.0)
        channeling = warning
        queue_redraw()

func _draw() -> void:
    var center := size * 0.5
    var bar := Rect2(13.0, center.y - 3.0, size.x - 26.0, 6.0)
    draw_rect(bar.grow(2.0), INK)
    draw_rect(bar.grow(1.0), GOLD, false, 1.0)
    draw_rect(Rect2(bar.position, Vector2(bar.size.x * fraction, bar.size.y)), EMBER)
    draw_line(bar.position, bar.position + Vector2(bar.size.x * fraction, 0), LIGHT, 1.2)
    for i in range(1, 4):
        var at := bar.position + Vector2(bar.size.x * 0.25 * i, 0.0)
        draw_line(at, at + Vector2(0, 6), INK, 2.0)
    for side in [-1.0, 1.0]:
        var point: Vector2 = center + Vector2(side * (bar.size.x * 0.5 + 7), 0.0)
        var diamond := PackedVector2Array([point + Vector2.UP * 10, point + Vector2.RIGHT * 8,
            point + Vector2.DOWN * 10, point + Vector2.LEFT * 8])
        draw_colored_polygon(diamond, INK)
        diamond.append(diamond[0])
        draw_polyline(diamond, GOLD, 1.5, true)
        draw_circle(point, 3.7, LIGHT if channeling else EMBER, true, -1.0, true)
