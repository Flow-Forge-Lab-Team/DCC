# Asset catalog and recovery

Target **$0 additional spending**. Check owned resources, included subscription allowances, free licensed libraries and custom Blender or Unreal work first. For a paid proposal, show price, alternatives tried, limitations, expected improvement and recurring costs. Obtain individual approval before purchasing.

## Register an asset

Add a row when selecting a source. Include approved concept references, audio and generated work. Keep personal information, keys, receipts and private download links outside the repository. Use a public source URL or a non-sensitive library reference.

| Asset ID and category | Origin and version | License and credit obligations | Source location and changes | Unreal destination | Quality, cost and approval | Backup and restore check |
| --- | --- | --- | --- | --- | --- | --- |
| M1-cast, M1-room, M1-sleep and M1-listen · concept v1 | Built-in OpenAI ImageGen, [inputs](m1/prompts.md) | Original generated studies for project review, no third-party source images | [Cast](m1/cast.png) informed [room](m1/apartment.png), both informed [sleep](m1/jack.png) and [listening](m1/duchess.png). Unchanged PNGs | Reference only, excluded from cook | $0 additional, proposed | Git originals, [restore check](m1/README.md) |
| M1-sill · insert v1 | Project geometry and shaders, UE 5.8.2 basic shapes and Procedural Mesh Component | Project source, engine components under the Unreal license, no separate asset pack | [Model and lights](../Source/Undercast/Apartment.cpp), [material recipe](../scripts/apartment-materials.py) | Runtime pawn, /Game/Apartment in staged project | $0 additional, [packaged review](m1/README.md) pending approval | Regenerate from Git with `scripts/mac --test` |
| M1-room · geometry, lighting, weather and room tone v2 | Original UE 5.8.2 work, engine meshes and Procedural Mesh Component | Project sources and Unreal license | [Set](../Source/Undercast/ApartmentRoom.cpp), [camera and light](../Source/Undercast/Apartment.cpp), [shaders and mono loop recipes](../scripts/apartment-materials.py) | Apartment pawn and /Game/Apartment | $0 additional, [environment review](m1/environment.md) pending | Rebuild from Git with `scripts/mac --test` |
| M1-finishes · five scan pairs | Poly Haven [floorboards](https://polyhaven.com/a/old_wooden_floor_02) and [worn table](https://polyhaven.com/a/wood_table_worn) at 2K, [plaster](https://polyhaven.com/a/grey_plaster), [wool](https://polyhaven.com/a/poly_wool_herringbone) and [linen](https://polyhaven.com/a/rough_linen) at 1K | [CC0](https://polyhaven.com/license), no required attribution | [Diffuse and DX normal JPEGs](../Art/Apartment) with metadata stripped losslessly. World projections, tints, roughness and plaid in the shader | /Game/Apartment/Surfaces | $0, environment study | Source files in Git. Editor import during Mac build |

A planned character or candidate library is not an imported asset. For generated material, record the tool, repeatable inputs where permitted and source edits. Evaluate geometry, rig, materials, texture memory, distance behavior and frame cost as applicable. Verify usage rights before sharing files.

## Storage rules

1. Keep project definitions, approved editable sources, recipes and necessary game assets versioned wherever licenses allow. Decide how a teammate can restore each large binary before importing it. Confirm quota and cost before adopting Git LFS.
2. Keep bulky working libraries on SamsungDev. Place disposable caches, intermediates and large temporary builds under `/Volumes/SamsungDev/AgentScratch/DCC/<session-id>`. Stop large build work if the volume is absent.
3. Give irreplaceable sources a versioned second copy on independent storage. Record the revision or checksum and last successful restore. A second folder on the same disk cannot protect against disk loss.
4. Restore to a clean location, compare the source, repeat the import or load the saved asset, and inspect a representative scene before retiring a working copy.
