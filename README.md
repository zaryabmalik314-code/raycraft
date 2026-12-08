# RayCraft

**Lahore, ray traced from scratch in C++.** Minar-e-Pakistan, a Badshahi-style mosque and a reflecting pool at sunset,
built only from RayCraft's own shapes, marble and sandstone textures, and rendered by following rays of light through every pixel.
No graphics library: only the C++ standard library.

![Lahore at sunset](renders/lahore_hd.png)

Watch the camera fly around it: [renders/lahore.mp4](renders/lahore.mp4)

Zaryab Malik, Roll No. 069, BS-CMAI, Lahore Garrison University. OOP project, instructor Ms. Fizza Shabbir.

## What it can do

- **8 shapes:** sphere, plane, triangle, cylinder, cone, and cube / box, pyramid, tetrahedron, gem, prism built from triangles
- **Materials:** matte, metal, glass, glowing light, and textured
- **Textures:** marble and brick made from Perlin noise, or any picture wrapped onto a shape
- **Type a sentence, get a picture:** `.\raycraft "a glass pyramid next to 2 gold cubes at sunset"`
- **Video:** `.\animate.ps1` flies the camera around a scene and saves an MP4
- Scene files with line-numbered error messages, multithreaded rendering on every CPU core

## Lahore scene

```powershell
python tools\make_lahore_scene.py         # writes scenes\lahore.txt (157 objects)
.\build.ps1 scenes\lahore.txt        # one picture
.\animate.ps1                         # 6 second video, renders\lahore.mp4
```

Domes are spheres sitting on cylinders, minarets are stacked cylinders with cones on top, the buildings are textured boxes,
and the pool is a nearly perfect mirror, which is why the mosque appears upside down in it.

## Textures

![Textures](renders/textures.png)

`Texture` is the third abstract class: `SolidColour`, `MarbleTexture`, `BrickTexture` and `ImageTexture` all answer
`value(u, v, point)`. To use your own picture (for example a logo):

```powershell
.\tools\to_texture.ps1 C:\path\to\logo.png       # -> textures\logo.ppm
```

then in a scene file: `texture logo image textures/logo.ppm` and `material logoM textured logo`.

## Type a sentence, get a picture

```powershell
.\raycraft "3 glass balls and 1 gold ball on a checker floor at sunset"
.\raycraft "many colourful balls on a mirror floor"
.\raycraft "a huge glowing orange ball and 5 small chrome balls at night"
.\raycraft "two big red shiny balls and a glass bubble on grass"
.\raycraft "a glass pyramid next to 2 gold cubes on a checker floor at sunset"
.\raycraft "a diamond and 3 glowing pink cylinders at night"
```

![Generator examples](renders/generator_examples.png)
![Generator shapes](renders/generator_shapes.png)

`SceneGenerator` (`src/scene_generator.h`) reads the sentence word by word and writes an ordinary scene file
(`scenes/generated.txt`), which the normal `SceneLoader` then renders. No AI model: it is a word parser.

| Kind of word | Words it knows |
|---|---|
| How many | 1, 2, 3 ..., a, two, few, several, dozen, many, hundred |
| Size | tiny, small, big, large, huge, giant |
| Colour | red, green, blue, yellow, orange, purple, pink, white, black, grey, cyan, brown, colourful / rainbow |
| Material | glass, crystal, diamond, water, bubble, gold, silver, copper, chrome, mirror, metal, shiny, rough, matte, glowing / neon |
| Shape | ball / sphere / orb, cube / box / block, pyramid, cylinder / pillar / tube, cone, tetrahedron / triangle, gem / diamond, prism / wedge |
| Floor (after "on") | checker, mirror, grass, sand, snow, wood, lake, any colour; "in space" for no floor |
| Sky | sunset, night, space, cloudy, day |
| Quality | quick, hd |

It prints what it understood and any words it did not.

## Build and run

Needs g++ with C++17 (on Windows: `winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT`, then open a new terminal).

```powershell
.\build.ps1                                  # renders scenes\hero.txt  -> renders\hero.bmp
.\build.ps1 scenes\cover.txt renders\cover   # any scene file, any output name
```

Or by hand:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp -o build/raycraft.exe
.\build\raycraft.exe scenes\hero.txt renders\hero
```

Output is written as both `.ppm` (plain text) and `.bmp` (opens in Windows Photos).

| Scene | Objects | Size | Samples | Time on this laptop |
|---|---|---|---|---|
| `scenes/hero.txt` | 4 | 800 x 450 | 200 | 2.6 s |
| `scenes/hero_hd.txt` | 4 | 1920 x 1080 | 500 | 38 s |
| `scenes/cover.txt` | 480 | 800 x 450 | 100 | 13 s |

The renderer uses every CPU core (one thread per core, rows shared between them).

## Shapes

| Shape | Class | Scene file line |
|---|---|---|
| Sphere | `Sphere` | `sphere <x y z> <radius> <material>` |
| Flat floor | `Plane` | `plane <point> <normal> <material>` |
| Triangle | `Triangle` | `triangle <a> <b> <c> <material>` |
| Cylinder | `Cylinder` | `cylinder <base x y z> <radius> <height> <material>` |
| Cone | `Cone` | `cone <base x y z> <radius> <height> <material>` |
| Cube, pyramid, tetrahedron, gem, prism | `Mesh` (made of `Triangle`s) | `cube <base x y z> <size> <turnDegrees> <material>` (same for the others) |

![All shapes](renders/shapes.png)

`scenes/shapes.txt` has one of each. `Cylinder` and `Cone` solve their own quadratic, like `Sphere`.
`Mesh` holds a list of triangles (composition) and builds each shape in a static factory function such as `Mesh::cube()`.

## Class design

Two abstract classes carry the whole program. The renderer only ever talks to `Hittable` and `Material`; it never knows which shape or material it is dealing with.

![Class diagram](docs/class_diagram.png)

Full project report: `docs/report.html` (print to PDF from any browser).

```mermaid
classDiagram
    class Hittable {
        <<abstract>>
        +hit(ray, tMin, tMax, rec)* bool
        +~Hittable() virtual
    }
    class Sphere
    class Plane
    class Triangle
    class Cylinder
    class Cone
    class Mesh
    class Scene {
        -vector~Hittable*~ objects
        -vector~Material*~ materials
        +add(Hittable*)
        +addMaterial(Material*)
    }
    Hittable <|-- Sphere
    Hittable <|-- Plane
    Hittable <|-- Triangle
    Hittable <|-- Cylinder
    Hittable <|-- Cone
    Hittable <|-- Mesh
    Mesh *-- Triangle
    Hittable <|-- Scene

    class Material {
        <<abstract>>
        +scatter(in, rec, attenuation, scattered)* bool
        +~Material() virtual
    }
    class Lambertian
    class Metal
    class Dielectric
    class Checker
    Material <|-- Lambertian
    Material <|-- Metal
    Material <|-- Dielectric
    Material <|-- Checker

    class Camera {
        +render(Hittable) Image
    }
    class SceneLoader {
        +load(path, Scene, Camera) bool
    }
    class Image {
        +savePPM(path) bool
        +saveBMP(path) bool
    }
    class Vec3T~T~
    class RayT~T~

    Scene o-- Hittable
    Scene o-- Material
    Camera ..> Image : creates
    SceneLoader ..> Scene : fills
    RayT~T~ *-- Vec3T~T~
```

## Where each OOP topic is used

| Topic | Where |
|---|---|
| Abstract class, pure virtual function | `Hittable::hit() = 0`, `Material::scatter() = 0`, `Texture::value() = 0` |
| Run-time polymorphism | `Scene::hit()` loops over `vector<Hittable*>`; `Camera::rayColour()` calls `rec.mat->scatter()` |
| Virtual destructor | `~Hittable()` and `~Material()`; `Scene::clear()` deletes through base pointers |
| Inheritance | 6 shape classes + `Scene` from `Hittable`; 5 materials from `Material` |
| Composition | `Mesh` has a `vector<Triangle>`; `Textured` has a `Texture`; `MarbleTexture` has a `Perlin`; `Scene` owns objects, materials, textures |
| Static member functions | `Mesh::cube()`, `Mesh::pyramid()`, ... build shapes (factory) |
| Operator overloading | `Vec3T`: `+ - * /`, unary `-`, `+= *= /=`, `[]` in `vec3.h` |
| Friend function | `operator<<` for `Vec3T` (left operand is `std::ostream`) |
| Virtual function with a default | `Material::emitted()` returns black; only `Light` overrides it |
| Class templates | `Vec3T<T>` in `vec3.h`, `RayT<T>` in `ray.h` |
| File handling | `SceneLoader` reads with `ifstream` + `getline`; `Image` writes PPM (text) and BMP (`ios::binary`); `ImageTexture` reads PPM pictures; `SceneGenerator` writes scene files |
| Encapsulation | private data with accessors in `Vec3T`, `RayT`, `Image`, `Camera` internals |

## Scene file format

```
# comments start with #
image    <width> <aspectW> <aspectH>
quality  <samplesPerPixel> <maxBounces>
camera   <fromX fromY fromZ>  <atX atY atZ>  <fieldOfView>
lens     <blurAngle> <focusDistance>
material <name> lambertian <r g b>
material <name> metal      <r g b> <fuzz>
material <name> dielectric <refractionIndex>
material <name> checker    <r g b> <r g b> <squareSize>
sphere   <x y z> <radius> <material>
plane    <px py pz> <nx ny nz> <material>
triangle <ax ay az> <bx by bz> <cx cy cz> <material>
sky      <top r g b> <horizon r g b>
material <name> light      <r g b> <strength>
material <name> textured   <textureName>
texture  <name> marble <r g b> <vein r g b> <scale>
texture  <name> brick  <r g b> <mortar r g b> <brickHeight>
texture  <name> image  <file.ppm>
box      <minX minY minZ> <maxX maxY maxZ> <material>
cylinder <baseX baseY baseZ> <radius> <height> <material>
cone     <baseX baseY baseZ> <radius> <height> <material>
cube | pyramid | tetrahedron | gem | prism  <baseX baseY baseZ> <size> <turnDegrees> <material>
```

A mistake in the file gives the line number, for example `line 7: material 'gold' is not defined above this line`.

## Adding a new shape or material

This is the point of the design. To add a new shape:

1. Write one class that inherits `Hittable` and overrides `hit()`.
2. Add one `else if` to `SceneLoader::load()` so scene files can use it.

Nothing in `Camera`, `Scene` or any other shape changes. `Checker` was added this way after the renderer was finished.

## Progress, day by day

| Day | Result |
|---|---|
| 1 | ![](renders/day1_gradient.png) Vec3 with operator overloading, Ray, PPM/BMP output |
| 2 | ![](renders/day2_sphere.png) Abstract `Hittable`, `Sphere` (ray-sphere quadratic) |
| 3 | ![](renders/day3_scene.png) `Scene` list, `Plane`, `Triangle`, camera, anti-aliasing |
| 4 | ![](renders/day4_diffuse.png) Abstract `Material`, `Lambertian`, bouncing light, gamma |
| 5 | ![](renders/day5_materials.png) `Metal`, `Dielectric` (glass), lens blur |
| 6 | ![](renders/day6_from_file.png) Class templates, scene files |
| 7 | ![](renders/cover.png) `Checker`, final scenes |

## The maths in one place

- Ray: `P(t) = A + t·b`
- Ray hits sphere when `(b·b)t² + 2b·(A−C)t + (A−C)·(A−C) − r² = 0`; discriminant < 0 means a miss
- Mirror reflection: `r = d − 2(d·n)n`
- Refraction: `n₁ sin θ₁ = n₂ sin θ₂` (Snell's law), with Schlick's approximation for how much glass reflects
- Each pixel averages many random rays (Monte Carlo), which gives smooth edges and soft shadows

## Reference

Peter Shirley, Trevor David Black, Steve Hollasch, *Ray Tracing in One Weekend*, raytracing.github.io. The maths follows the book; the class design (separate `Plane`/`Triangle`, `Scene` owning materials, scene file loader, templates, BMP writer, threads) is this project's own.
