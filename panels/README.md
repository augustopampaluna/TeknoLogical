# Panels

`panels/` holds the editable masters. `res/TL_*.svg` are generated from them and are what VCV Rack loads and what ships in the plugin package.

## Workflow

1. Edit `panels/TL_<Name>.svg` in Inkscape.
2. Convert visible text to paths (Path > Object to Path). Keep the editable copy in the hidden `texts-editables` layer.
3. Export the release panels:

   ```
   python3 panels/export_panels.py
   ```

   The script removes what Rack never draws: hidden layers (`reff` reference images, `components`, `texts-editables`), `<image>` and `<text>` elements, and Inkscape metadata. It then checks that every drawn element is unchanged and writes nothing if it is not. It also stops if a master has visible `<text>` or `<image>`.
4. Commit both the master and the exported `res/` file.

To place components, read the positions from the master, because the hidden `components` layer is only there:

```
python3 panels/svg_positions_to_vcv.py panels/TL_<Name>.svg
```

`check_panels.py` lists any visible `<text>` or `<image>` in a master.

## Style guide

**Size**
- Height 128.5 mm (3U). Width in whole HP (5.08 mm): 3, 6, 9, 12, 18 or 24 HP.

**Layers**

| Layer | Visible | Content |
| --- | --- | --- |
| `lines` | yes | Background, frames, lines |
| `texts-path` | yes | All panel text, as paths |
| `texts-editables` | no | Same text as editable `<text>`, for later changes |
| `components` | no | Component markers read by `svg_positions_to_vcv.py` |
| `reff` | no | Reference images |

**Colors**
- Lines and frames: cyan `#00ffff`. Text: white `#ffffff`. Background: dark (`#000000` / `#1a1a1a`).

**Type**
- One family: **Consolas**, always converted to paths.
- Typical sizes, in mm of text height:

| Use | Size |
| --- | --- |
| Labels (IN, OUT, TRIG, VOL, PAN) | 3.5–3.6 |
| Short labels inside channel strips (L, R) | 3.2 |
| Small labels (M, S) | 2.8 |
| Channel and step numbers | 2.1 |

**Logo**
- "TL" mark and the "TeknoLogical" wordmark, in the same place and size as on the other panels of the same width. Copy them from an existing panel and do not retype them.

**Known exception**
- `TL_Treex.svg` draws two visible elements in the `texts-editables` layer (`path8`, `text8`) in Vladimir Script. To match the suite, retype them in Consolas, convert to paths, move them to `texts-path`, and export.
