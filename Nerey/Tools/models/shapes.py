"""Градивни форми за моделите. Работи се в координатите на Unreal: сантиметри, X напред, Y надясно, Z нагоре.

Всяка форма дава точки, нормали, UV (1 = 1 метър) и износване по ръбовете (цвят на върха, червен канал).
Материалът на Unreal показва ръжда там, където износването е голямо.
"""
import math
import random

import bpy
from mathutils import Matrix, Vector
from mathutils.geometry import tessellate_polygon

V = Vector
RNG = random.Random(4)


class Frame:
    """Местна система: a надясно, b нагоре, c навън от повърхността."""

    def __init__(self, origin=(0, 0, 0), a=(1, 0, 0), b=(0, 1, 0), c=(0, 0, 1)):
        self.o, self.a, self.b, self.c = V(origin), V(a), V(b), V(c)

    def point(self, p):
        return self.o + self.a * p[0] + self.b * p[1] + self.c * p[2]

    def direction(self, n):
        return self.a * n[0] + self.b * n[1] + self.c * n[2]

    def at(self, a=0, b=0, c=0, spin=0.0, tilt=0.0):
        """Нова система, преместена и завъртяна около c (spin) и около a (tilt), в градуси."""
        m = Matrix.Rotation(math.radians(spin), 3, "Z") @ Matrix.Rotation(math.radians(tilt), 3, "X")
        return Frame(self.point((a, b, c)), *(self.direction(m.col[i]) for i in range(3)))


WORLD = Frame()
FLOOR = Frame()
CEILING = Frame((0, 0, 240), (1, 0, 0), (0, 1, 0), (0, 0, -1))
RIGHT = Frame((0, 200, 0), (1, 0, 0), (0, 0, 1), (0, -1, 0))
LEFT = Frame((0, -200, 0), (1, 0, 0), (0, 0, 1), (0, 1, 0))
BACK = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0))
FRONT = Frame((700, 0, 0), (0, 1, 0), (0, 0, 1), (-1, 0, 0))
# Предмет с лице към +X, както го очаква кодът.
FACE_X = Frame((0, 0, 0), (0, 1, 0), (0, 0, 1), (1, 0, 0))


class Model:
    def __init__(self, name):
        self.name = name
        self.points, self.normals, self.wear = [], [], []
        self.faces, self.uvs, self.slots, self.materials = [], [], [], []

    def add(self, points, normals, faces, uvs, mat, wear=0.0, frame=WORLD):
        """uvs са по точка. wear е число или списък по точка."""
        base = len(self.points)
        if mat not in self.materials:
            self.materials.append(mat)
        slot = self.materials.index(mat)
        self.points += [frame.point(p) for p in points]
        self.normals += [frame.direction(n).normalized() for n in normals]
        self.wear += wear if isinstance(wear, list) else [wear] * len(points)
        self.uvs += uvs
        self.faces += [[base + i for i in f] for f in faces]
        self.slots += [slot] * len(faces)

    # ------------------------------------------------------------ Кутия

    def box(self, center, size, mat, frame=WORLD, bevel=0.35, wear=1.0, inset=2.5):
        """Кутия със заоблени ръбове."""
        h = [s / 2 for s in size]
        b = min(bevel, min(h) * 0.45)
        shift = (RNG.random(), RNG.random())
        P, N, U, W, F = [], [], [], [], []
        index = {}
        for axis in range(3):
            i, j = [k for k in range(3) if k != axis]
            for sign in (-1, 1):
                rings = []
                for k in (i, j):
                    outer = h[k] - b
                    inner = max(outer - inset, outer * 0.6)
                    rings.append((-outer, -inner, inner, outer))
                for m, u in enumerate(rings[0]):
                    for n, v in enumerate(rings[1]):
                        p = [0.0] * 3
                        p[axis], p[i], p[j] = sign * h[axis], u, v
                        normal = [0.0] * 3
                        normal[axis] = sign
                        index[axis, sign, m, n] = len(P)
                        P.append([p[k] + center[k] for k in range(3)])
                        N.append(normal)
                        W.append(wear if m in (0, 3) or n in (0, 3) else 0.0)
                        # V следва височината, за да не лягат текстурите настрани.
                        uv = (p[i] / 100, p[j] / 100) if j == 2 or axis == 2 else (p[j] / 100, p[i] / 100)
                        U.append((uv[0] + shift[0], uv[1] + shift[1]))
                for m in range(3):
                    for n in range(3):
                        F.append([index[axis, sign, m, n], index[axis, sign, m + 1, n],
                                  index[axis, sign, m + 1, n + 1], index[axis, sign, m, n + 1]])
        # Скосени ръбове и ъгли между стените.
        for free in range(3):
            p, q = [k for k in range(3) if k != free]
            for sp in (-1, 1):
                for sq in (-1, 1):
                    def edge(axis, sign, other, other_sign, t):
                        i, _ = [k for k in range(3) if k != axis]
                        o = 3 if other_sign > 0 else 0
                        return index[(axis, sign, o, t) if other == i else (axis, sign, t, o)]
                    for t in range(3):
                        F.append([edge(p, sp, q, sq, t), edge(p, sp, q, sq, t + 1),
                                  edge(q, sq, p, sp, t + 1), edge(q, sq, p, sp, t)])
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    e = lambda s: 3 if s > 0 else 0
                    F.append([index[0, sx, e(sy), e(sz)], index[1, sy, e(sx), e(sz)], index[2, sz, e(sx), e(sy)]])
        self.add(P, N, F, U, mat, W, frame)

    # ------------------------------------------------------------ Въртене и тръби

    def lathe(self, profile, mat, frame=WORLD, sides=24, wear=0.6, smooth=38, squash=1.0):
        """Завърта профил [(радиус, височина по c)] около оста c."""
        steps = []
        for (r0, z0), (r1, z1) in zip(profile, profile[1:]):
            d = V((r1 - r0, z1 - z0))
            steps.append(V((d.y, -d.x)).normalized() if d.length > 1e-6 else V((1, 0)))
        # Посоката навън зависи от реда на профила: отдолу нагоре.
        limit = math.cos(math.radians(smooth))
        length = 0.0
        for s, ((r0, z0), (r1, z1)) in enumerate(zip(profile, profile[1:])):
            n0 = (steps[s] + steps[s - 1]).normalized() if s and steps[s].dot(steps[s - 1]) > limit else steps[s]
            n1 = (steps[s] + steps[s + 1]).normalized() if s + 1 < len(steps) and steps[s].dot(steps[s + 1]) > limit else steps[s]
            size = math.hypot(r1 - r0, z1 - z0)
            P, N, U, W, F = [], [], [], [], []
            for k in range(sides + 1):
                t = 2 * math.pi * k / sides
                x, y = math.cos(t), math.sin(t) * squash
                around = k / sides * 2 * math.pi * max(r0, r1) / 100
                for r, z, n, u in ((r0, z0, n0, length), (r1, z1, n1, length + size)):
                    P.append((x * r, y * r, z))
                    N.append((x * n.x, y * n.x, n.y))
                    U.append((around, u / 100))
                    W.append(wear if size < 4 else wear * 0.35)
            for k in range(sides):
                a = 2 * k
                if r0 < 1e-5:
                    F.append([a, a + 3, a + 1])
                elif r1 < 1e-5:
                    F.append([a, a + 2, a + 1])
                else:
                    F.append([a, a + 2, a + 3, a + 1])
            self.add(P, N, F, U, mat, W, frame)
            length += size

    def cylinder(self, radius, height, mat, frame=WORLD, sides=24, bevel=0.3, wear=0.6):
        b = min(bevel, radius * 0.4, height * 0.4)
        self.lathe([(0, 0), (radius - b, 0), (radius, b), (radius, height - b), (radius - b, height), (0, height)],
                   mat, frame, sides, wear, smooth=20)

    def tube(self, path, radius, mat, frame=WORLD, sides=16, bend=0.0, caps=True, wear=0.05, closed=False):
        """Тръба или кабел по начупена линия. bend е радиусът на завоите."""
        path = fillet([V(p) for p in path], bend) if bend else [V(p) for p in path]
        count = len(path)
        tangents = []
        for i in range(count):
            before = path[i - 1] if i or closed else path[i]
            after = path[(i + 1) % count] if i + 1 < count or closed else path[i]
            tangents.append((after - before).normalized())
        side = tangents[0].orthogonal().normalized()
        P, N, U, F = [], [], [], []
        length = RNG.random() * 100
        rows = count + 1 if closed else count
        first_side = side
        for row in range(rows):
            i = row % count
            t = tangents[i]
            side = (side - t * side.dot(t)).normalized()
            if closed and row == count:
                side = first_side
            up = t.cross(side)
            if row:
                length += (path[i] - path[i - 1]).length
            for k in range(sides + 1):
                a = 2 * math.pi * k / sides
                n = side * math.cos(a) + up * math.sin(a)
                P.append(path[i] + n * radius)
                N.append(n)
                U.append((k / sides * 2 * math.pi * radius / 100, length / 100))
        for row in range(rows - 1):
            for k in range(sides):
                a = row * (sides + 1) + k
                F.append([a, a + 1, a + sides + 2, a + sides + 1])
        self.add(P, N, F, U, mat, wear, frame)
        if caps and not closed:
            for i, sign in ((0, -1), (count - 1, 1)):
                ring = P[i * (sides + 1):i * (sides + 1) + sides]
                self.add(ring, [tangents[i] * sign] * sides, [list(range(sides))],
                         [(p.x / 100, p.y / 100) for p in ring], mat, 1.0, frame)

    # ------------------------------------------------------------ Плочи

    def plate(self, outline, thickness, mat, frame=WORLD, hole=None, bevel=0.3, wear=1.0, margin=3.0):
        """Плоча от контур, лицето е на височина thickness по c. Контурите са функции shrink -> точки. hole може да е и списък от отвори."""
        def ring(points, inner, z, normal=None):
            count = len(points)
            result = []
            for i, p in enumerate(points):
                d = V(points[(i + 1) % count]) - V(points[i - 1])
                n = V((d.y, -d.x, 0)).normalized() * (-1 if inner else 1)
                result.append(((p[0], p[1], z), normal or n))
            return result

        def strip(a, b, wa, wb):
            count = len(a)
            P, N, U, F = [], [], [], []
            walk = 0.0
            for i in range(count + 1):
                k = i % count
                if i:
                    walk += (V(a[k][0]) - V(a[i - 1][0])).length
                for p, n in (a[k], b[k]):
                    P.append(p)
                    N.append(n)
                    flat = abs(n[2]) > 0.5
                    U.append((p[0] / 100, p[1] / 100) if flat else (walk / 100, p[2] / 100))
            for i in range(count):
                F.append([2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1])
            self.add(P, N, F, U, mat, [wa, wb] * (count + 1), frame)

        up = (0, 0, 1)
        loops = [(outline, False)] + [(one, True) for one in (hole if isinstance(hole, (list, tuple)) else [hole] if hole else [])]
        filled = []
        for shape, inner in loops:
            s = -1 if inner else 1
            outer = shape(0)
            top = shape(s * bevel)
            core = shape(s * (bevel + margin))
            strip(ring(outer, inner, 0), ring(outer, inner, thickness - bevel), wear, wear)
            strip(ring(outer, inner, thickness - bevel), ring(top, inner, thickness, up), wear, wear)
            strip(ring(top, inner, thickness, up), ring(core, inner, thickness, up), wear, 0.0)
            filled.append([V((p[0], p[1], 0)) for p in core])
        flat = [p for loop in filled for p in loop]
        triangles = tessellate_polygon(filled)
        self.add([(p.x, p.y, thickness) for p in flat], [up] * len(flat), [list(t) for t in triangles],
                 [(p.x / 100, p.y / 100) for p in flat], mat, 0.0, frame)
        backs = [V((p[0], p[1], 0)) for shape, _ in loops for p in shape(0)]
        triangles = tessellate_polygon([[V((p[0], p[1], 0)) for p in shape(0)] for shape, _ in loops])
        self.add(backs, [(0, 0, -1)] * len(backs), [list(t) for t in triangles],
                 [(p.x / 100, p.y / 100) for p in backs], mat, 0.0, frame)

    def picture(self, width, height, uv, mat, frame=WORLD):
        """Правоъгълник с част от картинка. uv: (ляво, горе, дясно, долу) от 0 до 1."""
        w, h = width / 2, height / 2
        l, t, r, b = uv
        self.add([(-w, -h, 0), (w, -h, 0), (w, h, 0), (-w, h, 0)], [(0, 0, 1)] * 4, [[0, 1, 2, 3]],
                 [(l, 1 - b), (r, 1 - b), (r, 1 - t), (l, 1 - t)], mat, 0.0, frame)

    def bolt(self, frame, radius=0.9, mat="Steel"):
        self.lathe([(radius * 1.7, 0), (radius * 1.7, 0.18), (radius * 1.55, 0.25), (radius, 0.25)], mat, frame, 14, 0.5)
        self.lathe([(radius, 0.2), (radius, radius * 0.8), (radius * 0.85, radius), (0, radius)], mat, frame.at(spin=RNG.uniform(0, 60)), 6, 1.0, smooth=1)

    # ------------------------------------------------------------ Готов обект

    def build(self):
        mesh = bpy.data.meshes.new(self.name)
        # Blender е с десни оси: Y се обръща и мерната единица е метър.
        flip = lambda v: V((v.x, -v.y, v.z))
        points = [flip(p) / 100 for p in self.points]
        normals = [flip(n) for n in self.normals]
        faces = []
        for face in self.faces:
            a, b, c = points[face[0]], points[face[1]], points[face[2]]
            geometric = (b - a).cross(c - a)
            wanted = sum((normals[i] for i in face), V((0, 0, 0)))
            faces.append(face if geometric.dot(wanted) >= 0 else face[::-1])
        mesh.from_pydata(points, [], faces)
        for name in self.materials:
            mesh.materials.append(bpy.data.materials.get(name) or bpy.data.materials.new(name))
        mesh.polygons.foreach_set("material_index", self.slots)
        mesh.polygons.foreach_set("use_smooth", [True] * len(faces))
        uv = mesh.uv_layers.new(name="UV")
        color = mesh.color_attributes.new("Wear", "BYTE_COLOR", "CORNER")
        for i, loop in enumerate(mesh.loops):
            uv.data[i].uv = self.uvs[loop.vertex_index]
            color.data[i].color_srgb = (self.wear[loop.vertex_index], 0, 0, 1)
        mesh.normals_split_custom_set_from_vertices(normals)
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        return obj


def fillet(path, radius, steps=6):
    result = [path[0]]
    for before, corner, after in zip(path, path[1:], path[2:]):
        d0, d1 = (before - corner), (after - corner)
        r = min(radius, d0.length * 0.48, d1.length * 0.48)
        start, end = corner + d0.normalized() * r, corner + d1.normalized() * r
        for k in range(steps + 1):
            t = k / steps
            result.append(start.lerp(corner, t).lerp(corner.lerp(end, t), t))
    return result + [path[-1]]


def hang(a, b, sag, steps=14):
    """Провиснал кабел между две точки."""
    a, b = V(a), V(b)
    return [a.lerp(b, k / steps) - V((0, 0, sag * 4 * (k / steps) * (1 - k / steps))) for k in range(steps + 1)]


def rounded(width, height, radius, center=(0, 0), steps=7):
    """Контур на заоблен правоъгълник, обратно на часовниковата стрелка."""
    def shape(shrink):
        w, h, r = width / 2 - shrink, height / 2 - shrink, max(radius - shrink, 0.05)
        points = []
        for sx, sy, start in ((1, -1, -90), (1, 1, 0), (-1, 1, 90), (-1, -1, 180)):
            for k in range(steps + 1):
                t = math.radians(start + 90 * k / steps)
                points.append((center[0] + sx * (w - r) + r * math.cos(t), center[1] + sy * (h - r) + r * math.sin(t)))
        return points
    return shape


def chamfered(width, height, cut, soft=0.18):
    """Правоъгълник с отрязани ъгли. Връща функция shrink -> точки, както rounded."""
    def shape(shrink=0.0):
        w, h = width / 2 - shrink, height / 2 - shrink
        c = max(0.05, cut - shrink * 0.586)
        corners = [V((w, -h + c)), V((w, h - c)), V((w - c, h)), V((-w + c, h)), V((-w, h - c)), V((-w, -h + c)), V((-w + c, -h)), V((w - c, -h))]
        result = []
        for k, q in enumerate(corners):
            before, after = corners[k - 1], corners[(k + 1) % 8]
            reach = min(soft, (before - q).length * 0.4, (after - q).length * 0.4)
            a, b = q + (before - q).normalized() * reach, q + (after - q).normalized() * reach
            for t in (0, 0.25, 0.5, 0.75, 1):
                p = a.lerp(q, t).lerp(q.lerp(b, t), t)
                result.append((p.x, p.y))
        return result
    return shape
