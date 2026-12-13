import math
import re
import xml.etree.ElementTree as ET


def number(label, positive=False):
    value = float(input(label + ": "))
    if not math.isfinite(value) or positive and value <= 0:
        raise ValueError("Введите конечное число" + (" больше нуля." if positive else "."))
    return value


def integer(label, minimum=1):
    value = int(input(label + ": "))
    if value < minimum:
        raise ValueError(f"Минимальное значение для «{label}» — {minimum}.")
    return value


def color(label, allow_none=False):
    hint = "#RRGGBB или none" if allow_none else "#RRGGBB"
    value = input(f"{label} ({hint}): ").strip().lower()
    if re.fullmatch(r"#[0-9a-f]{6}", value) or allow_none and value == "none":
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
    stroke = color("Цвет контура")
    fill = color("Цвет заливки", True)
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
    count = integer("Количество точек (2 для отрезка)", 2)
    points = [(number(f"x{i}"), number(f"y{i}")) for i in range(count)]
    stroke = color("Цвет линии")
    thickness = number("Толщина линии", True)
    style = choice("Стиль", ("solid", "dashed", "dotted"))
    attrs = {"stroke": stroke, "stroke-width": str(thickness), "fill": "none"}
    if style == "dashed":
        attrs["stroke-dasharray"] = f"{4 * thickness} {2 * thickness}"
    elif style == "dotted":
        attrs.update({"stroke-dasharray": f"0 {2 * thickness}", "stroke-linecap": "round"})
    if count == 2:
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


def main():
    actions = {"1": square, "2": nested, "3": line, "4": gradient}
    while True:
        print("\n=== Генератор SVG ===\n1. Квадрат\n2. Вложенные квадраты"
              "\n3. Отрезок или ломаная\n4. Вариант 1 — градиентная заливка\n0. Выход")
        try:
            command = input("Выберите пункт: ").strip()
            if command == "0":
                return
            if command not in actions:
                print("Введите номер пункта от 0 до 4.")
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
