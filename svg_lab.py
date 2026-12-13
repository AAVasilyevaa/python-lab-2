import math
import re
import xml.etree.ElementTree as ET


NAMED_COLORS = frozenset("""
aliceblue antiquewhite aqua aquamarine azure beige bisque black blanchedalmond blue
blueviolet brown burlywood cadetblue chartreuse chocolate coral cornflowerblue cornsilk
crimson cyan darkblue darkcyan darkgoldenrod darkgray darkgreen darkgrey darkkhaki
darkmagenta darkolivegreen darkorange darkorchid darkred darksalmon darkseagreen
darkslateblue darkslategray darkslategrey darkturquoise darkviolet deeppink deepskyblue
dimgray dimgrey dodgerblue firebrick floralwhite forestgreen fuchsia gainsboro ghostwhite
gold goldenrod gray green greenyellow grey honeydew hotpink indianred indigo ivory khaki
lavender lavenderblush lawngreen lemonchiffon lightblue lightcoral lightcyan
lightgoldenrodyellow lightgray lightgreen lightgrey lightpink lightsalmon lightseagreen
lightskyblue lightslategray lightslategrey lightsteelblue lightyellow lime limegreen linen
magenta maroon mediumaquamarine mediumblue mediumorchid mediumpurple mediumseagreen
mediumslateblue mediumspringgreen mediumturquoise mediumvioletred midnightblue mintcream
mistyrose moccasin navajowhite navy oldlace olive olivedrab orange orangered orchid
palegoldenrod palegreen paleturquoise palevioletred papayawhip peachpuff peru pink plum
powderblue purple rebeccapurple red rosybrown royalblue saddlebrown salmon sandybrown
seagreen seashell sienna silver skyblue slateblue slategray slategrey snow springgreen
steelblue tan teal thistle tomato turquoise violet wheat white whitesmoke yellow
yellowgreen
""".split())


def number(label, positive=False, default=None):
    hint = f" [{default}]" if default is not None else ""
    raw = input(label + hint + ": ").strip()
    value = float(default if default is not None and not raw else raw)
    if not math.isfinite(value) or positive and value <= 0:
        raise ValueError("Введите конечное число" + (" больше нуля." if positive else "."))
    return value


def integer(label, minimum=1):
    value = int(input(label + ": "))
    if value < minimum:
        raise ValueError(f"Минимальное значение для «{label}» — {minimum}.")
    return value


def color(label, allow_none=False, named=False, default=None):
    formats = ["#RRGGBB"]
    if named:
        formats.append("имя цвета")
    if allow_none:
        formats.append("none")
    hint = " или ".join(formats)
    fallback = f" [{default}]" if default else ""
    value = input(f"{label} ({hint}){fallback}: ").strip().lower() or default
    if value and (re.fullmatch(r"#[0-9a-f]{6}", value) or
                  named and value in NAMED_COLORS or allow_none and value == "none"):
        return value
    raise ValueError(f"Ожидается {hint}.")


def choice(label, options):
    value = input(f"{label} ({' / '.join(options)}): ").strip().lower()
    if value not in options:
        raise ValueError("Выберите одно из предложенных значений.")
    return value


def rectangle(svg, cx, cy, side, stroke, fill, thickness):
    ET.SubElement(svg, "rect", x=str(cx - side / 2), y=str(cy - side / 2),
                  width=str(side), height=str(side), stroke=stroke, fill=fill,
                  attrib={"stroke-width": str(thickness)})


def square(svg):
    cx = number("Центр x")
    cy = number("Центр y")
    side = number("Сторона", True)
    stroke = color("Цвет контура", named=True)
    fill = color("Цвет заливки", allow_none=True, named=True)
    rectangle(svg, cx, cy, side, stroke, fill, number("Толщина контура", True))


def nested(svg):
    cx = number("Центр x")
    cy = number("Центр y")
    side = number("Внешняя сторона", True)
    count = integer("Количество квадратов")
    step = number("Шаг вложенности", True)
    start = bytes.fromhex(color("Начальный цвет")[1:])
    end = bytes.fromhex(color("Конечный цвет")[1:])
    thickness = number("Толщина контура", True)
    for i in range(count):
        size = side - 2 * i * step
        if size <= 0:
            break
        t = i / (count - 1) if count > 1 else 0
        stroke = "#" + bytes(round(a + (b - a) * t) for a, b in zip(start, end)).hex()
        rectangle(svg, cx, cy, size, stroke, "none", thickness)


def line(svg):
    points = []
    while True:
        raw = input("Точка x y (пустая строка — закончить): ").strip()
        if not raw:
            break
        parts = raw.split()
        if len(parts) != 2:
            raise ValueError("Введите две координаты через пробел.")
        x, y = map(float, parts)
        if not (math.isfinite(x) and math.isfinite(y)):
            raise ValueError("Координаты должны быть конечными числами.")
        points.append((x, y))
    if len(points) < 2:
        raise ValueError("Введите как минимум две точки.")
    stroke = color("Цвет линии", named=True)
    thickness = number("Толщина линии", True)
    style = choice("Стиль", ("solid", "dashed", "dotted"))
    attrs = {"stroke": stroke, "stroke-width": str(thickness), "fill": "none"}
    if style == "dashed":
        attrs["stroke-dasharray"] = f"{4 * thickness} {2 * thickness}"
    elif style == "dotted":
        attrs.update({"stroke-dasharray": f"0 {2 * thickness}", "stroke-linecap": "round"})
    if len(points) == 2:
        (x1, y1), (x2, y2) = points
        ET.SubElement(svg, "line", attrs, x1=str(x1), y1=str(y1), x2=str(x2), y2=str(y2))
    else:
        ET.SubElement(svg, "polyline", attrs, points=" ".join(f"{x},{y}" for x, y in points))


def gradient(svg):
    direction = choice("Направление", ("horizontal", "vertical", "diagonal"))
    start = color("Начальный цвет")
    end = color("Конечный цвет")
    if choice("Инверсия", ("да", "нет")) == "да":
        start, end = end, start
    defs = ET.SubElement(svg, "defs")
    paint = ET.SubElement(defs, "linearGradient", id="grad", x1="0%", y1="0%",
                          x2="0%" if direction == "vertical" else "100%",
                          y2="0%" if direction == "horizontal" else "100%")
    for offset, shade in (("0%", start), ("100%", end)):
        ET.SubElement(paint, "stop", offset=offset, attrib={"stop-color": shade})
    ET.SubElement(svg, "rect", width="100%", height="100%", fill="url(#grad)")


def board(svg):
    cell = integer("Размер клетки")
    colors = [color("Первый цвет", named=True, default="#000000"),
              color("Второй цвет", named=True, default="#ffffff")]
    if choice("Инверсия", ("да", "нет")) == "да":
        colors.reverse()
    for row, y in enumerate(range(0, int(svg.get("height")), cell)):
        for col, x in enumerate(range(0, int(svg.get("width")), cell)):
            ET.SubElement(svg, "rect", x=str(x), y=str(y), width=str(cell),
                          height=str(cell), fill=colors[(row + col) % 2])


def radial(svg):
    radius = number("Радиус", True)
    cx = number("Центр x", default=int(svg.get("width")) / 2)
    cy = number("Центр y", default=int(svg.get("height")) / 2)
    center = color("Цвет центра", named=True, default="#ffffff")
    edge = color("Цвет на границе", named=True, default="#000000")
    background = color("Цвет фона", named=True, default="#000000")
    defs = ET.SubElement(svg, "defs")
    paint = ET.SubElement(defs, "radialGradient", id="rad", cx="50%", cy="50%", r="50%")
    for offset, shade in (("0%", center), ("100%", edge)):
        ET.SubElement(paint, "stop", offset=offset, attrib={"stop-color": shade})
    ET.SubElement(svg, "rect", width="100%", height="100%", fill=background)
    ET.SubElement(svg, "circle", cx=str(cx), cy=str(cy), r=str(radius), fill="url(#rad)")


def main():
    actions = {"1": square, "2": nested, "3": line, "4": gradient, "5": board, "6": radial}
    while True:
        print("\n=== Генератор SVG ===\n1. Квадрат\n2. Вложенные квадраты"
              "\n3. Отрезок или ломаная\n4. Вариант 1 — градиентная заливка"
              "\n5. Вариант 2 — шахматная доска\n6. Вариант 3 — круг с радиальным градиентом\n0. Выход")
        try:
            command = input("Выберите пункт: ").strip()
            if command == "0":
                return
            if command not in actions:
                print("Введите номер пункта от 0 до 6.")
                continue
            width = integer("Ширина холста")
            height = integer("Высота холста")
            svg = ET.Element("svg", xmlns="http://www.w3.org/2000/svg", width=str(width),
                             height=str(height), viewBox=f"0 0 {width} {height}")
            actions[command](svg)
            filename = input("Имя выходного файла: ").strip()
            if not filename:
                raise ValueError("Имя файла не может быть пустым.")
            ET.ElementTree(svg).write(filename, encoding="utf-8", xml_declaration=True)
            print(f"Сохранено: {filename} ({width}×{height})")
        except (ValueError, OSError, OverflowError) as error:
            print(f"Проверьте введённые данные: {error}")
        except (EOFError, KeyboardInterrupt):
            return


if __name__ == "__main__":
    main()
