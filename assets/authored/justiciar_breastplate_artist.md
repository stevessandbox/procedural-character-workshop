# Artist Justiciar breastplate

Stage 9B.11 modelling and export note.

## Modelling

The breastplate was modelled in Blender 4.5 as an editable control cage, not as a station loft.

- Right-half cage with a centre ridge, neck scoop, arm openings, waist taper, and a dropped hem.
- Mirror and Subdivision Surface kept live on `breastplate_cage`.
- Edge creases hold the boundary and the centre ridge.
- The finished plate is duplicated from that cage, normals are made to face the chest, then Solidify gives 0.010 m thickness.
- Bevel and Weighted Normal finish the steel edges.
- `breastplate_trim` is a separate gold border and rolled lip built from the subdivided shell boundary.

The Knight Templar turnaround is the visual reference. The existing lofted `justiciar_breastplate.glb` is only a comparison baseline.

## Coordinates and fit

Authored in PCW bind space: metres, right-handed, `+X` right, `+Y` up, `+Z` forward. Origin is the world origin. The plate is placed for the existing chest attachment and does not change the skeleton or body.

Measured finished plate:

- Width 0.447 m
- Height 0.446 m, `y` 1.126–1.572
- Centre-ridge chest projection 0.298 m
- Waist half-width 0.175 m
- Top sits 0.004 m below the gorget
- Hem overlaps `fauld_0`

The front centre remains available for the separate chest emblem.

## Materials and UVs

- `breastplate` uses `steel_blackened`
- `breastplate_trim` uses `gold_worn`
- Both meshes have UVs from Smart UV Project
- No texture maps were authored; the brief asked for restrained materials and deferred detailed weathering

## Export

`justiciar_breastplate_artist.glb` contains `breastplate` and `breastplate_trim`, with positions, normals, UVs, and material assignments. Export keeps PCW axes (`export_yup=False`). Khronos glTF Validator: 0 errors, 0 warnings.

Rebuild from the modelling script if the cage recipe needs to be regenerated:

```text
blender.exe --background --python assets/authored/model_justiciar_breastplate_artist.py
```

The `.blend` is the editable project. The cage remains available for further hand modelling.

## Files

- `assets/authored/justiciar_breastplate_artist.blend`
- `assets/authored/justiciar_breastplate_artist.glb`
- `assets/authored/model_justiciar_breastplate_artist.py`
