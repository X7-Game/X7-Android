# Making models that look 1:1 like the real console

This guide is for anyone (person or AI agent) who builds a console or media
model in `assets/models/src/`. The format rules are in
[README.md](README.md): sizes in cm, triangle limits, RGB565 materials, no
logos, picture areas, system files. This guide covers the part those rules
can't check: **does it look like the real thing?**

## The bar

A model is done when someone who owned the console recognises it at once,
in the frontend, from its shape and colours alone. There are no logos or text
to help, so the shape and colour have to do all the work.

Accurate numbers are not enough on their own. The first N64, PS2, PSP and NDS
models were measured carefully from photos, but the renders were never
compared with the photos, and some don't look like the console (see
[Lessons from the first four](#lessons-from-the-first-four)). **The render
decides, not the measurements.**

## How the frontend shows a model

Know what your model will be judged in:

- **Size.** The frontend draws at 320 x 240. The Home carousel fits each
  console into a box of 168 x 101 pixels, so on a 26 cm console 1 cm is about
  6 px, and a 3 mm detail is about 2 px. The previews (`render.py`) are the same
  320 x 240 frame, doubled.
- **Cameras.** Home carousel (consoles): yaw 35, pitch 22. Game carousel
  (media): yaw 18, pitch 8. Insertion: the system file's `view`. Every camera
  looks from above, at a pitch of 8 to 30 degrees.
- **Shading.** Flat shading, one key light from the upper left and front, and a weak fill. A face's
  colour is multiplied by 0.42 (facing away from the light) up to about 1.0
  (facing it).
  There are no highlights, no reflections and no textures except the picture
  area.
- **Colour depth.** RGB565: 32 levels of red and blue, 64 of green. Dark
  colours have very few steps between them.

## 1. Pick the exact unit

Model one real product: one model number, one revision, one colour.

- Write it in the first line of the script's docstring, with the model number
  (for example "Nintendo DS, the original model (NTR-001, platinum silver)").
- If the brief doesn't say which revision, ask the owner before you start.
  For example: PS2 "fat" or slim, PSP-1000, 2000, 3000 or Go, DS or DS Lite.
  Don't pick one silently.
- Don't mix revisions. Every feature must come from the same unit: its ports,
  switches, vents and lid.

## 2. Collect the references before writing any code

You need straight views to measure on, and angled views to compare with:

| View | Use |
|---|---|
| Straight front, top (plan), side, back | measuring; `silhouette.py` |
| Front-left and front-right from above (like the Home camera) | comparing the render |
| Close-ups of the slot, lid, ports, switches, buttons | the details |
| The media, front and back, and seated in the console | the media model and the insertion |
| The console opened (lid up, tray out, door open) | the moving parts |

- **Where to look:** Wikimedia Commons first. Evan Amos's museum photos
  (named like `Nintendo-64-Console-FL.jpg`, `-FR`, `-BL`, `-Set`) are shot on a white
  background with even light, at consistent angles. Use teardown and
  product-listing photos only for parts nothing else shows.
- **Real photos only:** not renders, fan art or other low-poly models. They
  copy someone else's mistakes.
- **Size:** take the real width, depth and height from the maker's spec sheet
  or manual, and the media's size from its standard (a CD or DVD is 12 cm).
- **Keep the photos out of the repo** (their licences differ). Keep them in
  `out/reference/<id>/`, which git ignores, and list their Commons file names
  in the docstring so anyone can find them again.
- **Never invent.** If no photo shows a part, find one that does. If you
  can't, say so in the report rather than guessing.

## 3. Write the recognition list

Before modelling, write in the docstring the 5 to 10 features that make this
console *this* console. Rank them by how much each adds when someone glances
at it. A typical order:

1. the overall silhouette and proportions (width : depth : height, how the
   masses step up or curve)
2. the big colour fields (a two-tone top, coloured switches, a different
   colour base)
3. the signature features (the cartridge slot and its flaps, the disc lid,
   the round lobes, the screen and its frame)
4. the controls and ports on the faces the camera sees (their type, count,
   order, shape and colour)
5. the smaller cues (vents, seams, LEDs, ribbed bases)

For each feature, write down its position and size in cm, its shape, its
colour, and whether it's raised, flush or recessed, and by how much. The
SNES script (`console_snes.py`) is a good example of such a list.

Every feature in the list must be visible from the Home camera, or from the
system's `view` for the parts used in the insertion. If one can't be seen,
say so.

## 4. Measure

- Measure only on straight views. On an angled photo, compare only lengths at
  the same depth.
- Set the scale from a known length: the overall width from the spec sheet,
  or a standard part such as a controller port or the media. Write down the
  pixels per cm, as `console_n64.py` does.
- Measure each key dimension in two different photos. If they differ by more
  than about 5%, find out why (lens distortion, a different revision, a
  mistake) before you go on.
- Put the numbers in named constants with comments, not as bare numbers inside
  the geometry.

## 5. The silhouette first

Build only the big masses first, the body's outline and steps, in about 150
triangles, and check them before adding any detail:

- **Straight views:** run `silhouette.py` against the front, top and side
  photos:

      python tools/models/silhouette.py assets/models/consoles/<id>.obj \
          out/reference/<id>/front.jpg --view front --crop x0,y0,x1,y1 \
          --dark 230 --out out/sil_front.png

  Use `--dark L` when the console is darker than the photo's background (most
  Commons photos are on white), and `--light L` when it's lighter. The tool
  needs Pillow (`pip install pillow`). In the overlay, red is photo only and blue is model only. Both should be
  thin lines along the edges. A solid patch of red or blue means a
  proportion is wrong. Fix it now: details never rescue a wrong silhouette.
- **The Home camera:** render at `--yaw 35 --pitch 22` and put it next to a
  front-left photo from above. The outline should match at a glance.

## 6. Then the details, in the list's order

- **Shape before paint.** A part that is raised or recessed on the real
  console is modelled raised or recessed, with its sides: a slot is a hole
  with walls, a lid is a plate with a step around it, a port has depth.
  Decals (`decal_xy`, `decal_xz`) are only for flush details such as vent
  slits, seams and LEDs.
- **True sizes and positions.** Don't enlarge a detail to make it readable.
  Make it readable with contrast (step 7) and depth.
- **The right control.** A slider is a slider, a push button is a button,
  and a rocker is a rocker. Use the real count, the real order from left to
  right, the real shape (round, oval, D-shaped, cross) and the real colour.
- **Ports and slots** keep their real shape (D-shaped, trapezoid, round) and
  proportions. A controller port is not a white rectangle.
- **Spend triangles where they show.** First the silhouette's curves, then
  the recognition list, then everything else. Hidden faces and faces that
  point down can go (README: faces that point down). Watch `stats()` against
  the limit: consoles 600, handhelds 450, media 250.

## 7. Colour

- **Sample from the photos:** pick a flat, evenly lit patch of each part,
  away from highlights and shadows, and average it over two or three photos.
  If a photo's white balance is off (its white or grey parts look tinted),
  correct for that first.
- **Give each real colour its own material.** On the SNES the shell, the
  purple sliders, the dust flaps and the ribbed base are all different
  colours. Keep them apart, up to the limit of 14 materials.
- **Gloss and matte:** the renderer has no shine, so a glossy part is shown
  by the slightly different value it has in the photos, not by a highlight.
- **Dark consoles need care.** Shading multiplies the colour by 0.42 to
  about 1.0. On a black of 20, that leaves about 2 RGB565 steps between a
  face in light and one in shadow, so the shapes flatten into one dark mass.
  - Lift the base so it shades: the Mega Drive's black is 40, "lifted so it
    shades".
  - Make openings, slots and grooves much darker than the base (about 5 to
    20).
  - Give the signature parts clearly different values. The Mega Drive reads
    at once because its silver ring (96) and red strip stand out from the
    black.
  - Check in the render that every step and recess shows.
- Every material is snapped to RGB565. Check the render, not the numbers
  in the script.

## 8. Geometry that renders cleanly

- **Every polygon must be flat.** A quad whose four corners aren't in one
  plane is split into two triangles with different normals. Under flat
  shading that shows as a crease, and many of them make a surface look
  crumpled (the first N64's deck). On a curved surface, build strips whose
  faces are each flat, or triangulate along the curve on purpose.
- **Curves get segments where they make the outline:** round lobes, rounded
  ends, a disc well. A curve that is seen edge-on needs more segments than
  one seen face-on. Where two curved parts meet, give them the same number of
  segments so there are no cracks.
- **Bevel the edges that catch the light in the photos.** Under flat shading,
  a chamfer is what tells a rounded edge from a sharp one. Don't bevel
  everything; that costs triangles and blurs the shape.
- **Winding:** render with `--nocull`. Any magenta is a back face, which
  would vanish in the frontend.

## 9. The media and the insertion

"1:1" includes how the game goes in:

- The media at its real size and outline: notches, grips, the label recess,
  and the hole of a disc.
- The picture area where the real label is, with the label's real
  proportions (`# image_aspect`).
- The insertion as on the real console: the same slot, the label facing the
  same way, and loaded the same way (top-loading, front-loading, lid, tray or
  door).
- The parts that move on the real console (dust flaps, lid, tray, door) move
  in the model, hinged where the real hinge is and opening as far as it does.
- `check.py assets/models/systems/<id>.json` must find nothing crossing
  anything.

## 10. The comparison loop

This is the step the first four models skipped, and it matters most.

1. For each angled reference photo, estimate its yaw and pitch. Render the
   model at the same angle (`render.py --yaw Y --pitch P`). Crop the photo
   to 4:3 and save it as an 8-bit RGB PNG, not interlaced (`sheet.py` reads
   only those; with Pillow, `.convert('RGB').save(...)`). Then put the two
   side by side with `sheet.py`.
2. Do the same at the frontend's cameras: the Home camera (35, 22) next to
   a front-left photo, and the insertion strip (`render.py --system`).
3. Go down the recognition list one feature at a time. Is it there? In the
   right place? The right size **compared with its neighbours**? The right
   colour? The right depth? Write down every mismatch.
4. Fix the mismatches and render again. Do at least two rounds. Stop only
   when a round finds nothing on the list.
5. **The squint test:** shrink the render and the photo to a quarter (about
   the size of the carousel's side models). They should still read as the
   same console. If the render needs a logo to be recognised, it isn't done.

## 11. What to hand in

- The script, its docstring with the exact unit, the reference file names,
  the real size and the recognition list.
- The previews: the console (35, 22), the media (18, 8) and the insertion
  strip.
- The comparison sheets from step 10 (render next to photo), and the
  silhouette overlays with their overlap (IoU) for the front, top and side.
- The triangle and material counts, and the `check.py` result.
- **Known differences** from the real console, and why (the triangle limit,
  no text). The owner decides whether they are acceptable. Don't hide them.

## Lessons from the first four

What the first N64, NDS, PS2 and PSP previews show:

- **N64:** the deck is creased all over (non-flat quads, see step 8), so it
  looks crumpled instead of smoothly sculpted, and the shapes of the top
  don't read from the Home camera. A charcoal console needs the dark-colour
  care in step 7.
- **PS2 (slim):** at the Home camera it reads as a plain black slab. Its
  layers, lid edge and front ports are too dark and too shallow to show at
  320 x 240. Steps 6 and 7: model their depth, and give them clearly
  different values.
- **PSP:** the rounded ends, the most recognisable curve of the PSP, are
  chunky and faceted. Step 8: give that curve its segments.
- **NDS:** the closest of the four. It still needs the comparison loop
  (step 10) to check its proportions against the photos.

In every case, the measurements in the docstring were careful, but nothing
showed that the result looked like the console. Step 10 is how you find out.
