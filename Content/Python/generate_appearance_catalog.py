"""Run in Unreal Editor: py generate_appearance_catalog.py [check|apply]."""

import math
import sys

import unreal as ue

CATALOG = "/Game/Characters/Appearance/DA_CharacterAppearanceCatalog"
ARCHETYPES = [
    ("Quinn", "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"),
    ("Manny", "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"),
]

# The array index is part of the appearance spec. Keep the default at index 0.
BODY_PALETTE = [
    (0.90, 0.90, 0.92, 1.0),
    (0.85, 0.20, 0.20, 1.0),
    (0.20, 0.45, 0.90, 1.0),
    (0.20, 0.80, 0.35, 1.0),
    (0.95, 0.75, 0.15, 1.0),
]
BODY_TINT_PARAMETER = "Paint Tint"


def validate_definitions():
    ids = set()
    for key, path in ARCHETYPES:
        if not key.strip() or key != key.strip() or ue.Name(key).is_none():
            raise ValueError(f"Invalid archetype ID: {key!r}")
        if ue.Name(key) in ids:
            raise ValueError(f"Duplicate archetype ID: {key}")
        ids.add(ue.Name(key))
        if not path.startswith("/Game/"):
            raise ValueError(f"{key}: expected a /Game/ mesh path, got {path!r}")
    for required in ("Quinn", "Manny"):
        if ue.Name(required) not in ids:
            raise ValueError(f"Missing required archetype: {required}")

    if not BODY_TINT_PARAMETER.strip() or ue.Name(BODY_TINT_PARAMETER).is_none():
        raise ValueError("Missing body tint parameter")
    if not 1 <= len(BODY_PALETTE) <= 256:
        raise ValueError("Body palette requires 1 to 256 colors")
    for index, rgba in enumerate(BODY_PALETTE):
        if len(rgba) != 4 or not all(math.isfinite(x) and 0 <= x <= 1 for x in rgba):
            raise ValueError(f"Invalid linear RGBA at index {index}: {rgba}")


def resolve_assets(assets):
    meshes = {}
    parameter = ue.Name(BODY_TINT_PARAMETER)
    skeleton = None
    for key, path in ARCHETYPES:
        if not assets.does_asset_exist(path):
            raise ValueError(f"{key}: missing mesh {path}")
        mesh = assets.load_asset(path)
        if not isinstance(mesh, ue.SkeletalMesh) or mesh.get_outermost().get_name() != path:
            raise ValueError(f"{key}: expected a skeletal mesh at {path}")
        rig = mesh.get_editor_property("skeleton")
        if not rig or (skeleton and rig != skeleton):
            raise ValueError(f"{key}: missing or incompatible skeleton")
        skeleton = rig

        slots = mesh.get_editor_property("materials")
        if not slots:
            raise ValueError(f"{key}: no body materials")
        for index, slot in enumerate(slots):
            material = slot.get_editor_property("material_interface")
            if not material or parameter not in ue.MaterialEditingLibrary.get_vector_parameter_names(material):
                raise ValueError(f"{key} slot {index}: missing vector parameter '{parameter}'")
        meshes[ue.Name(key)] = mesh

    return {
        "archetypes": meshes,
        "body_palette": [ue.LinearColor(*rgba) for rgba in BODY_PALETTE],
        "body_tint_parameter": parameter,
    }


def read_catalog(asset):
    # Copy containers to keep a snapshot independent of later property writes.
    return {
        "archetypes": dict(asset.get_editor_property("archetypes")),
        "body_palette": list(asset.get_editor_property("body_palette")),
        "body_tint_parameter": asset.get_editor_property("body_tint_parameter"),
    }


def comparable(values):
    return {
        "archetypes": {str(k).casefold(): v.get_path_name() if v else None for k, v in values["archetypes"].items()},
        "body_palette": [(c.r, c.g, c.b, c.a) for c in values["body_palette"]],
        "body_tint_parameter": values["body_tint_parameter"],
    }


def load_catalog(assets):
    if not assets.does_asset_exist(CATALOG):
        return None
    asset = assets.load_asset(CATALOG)
    if not isinstance(asset, ue.CharacterAppearanceCatalog) or asset.get_outermost().get_name() != CATALOG:
        raise ValueError(f"Unexpected asset at {CATALOG}")
    if asset.get_outermost() in ue.EditorLoadingAndSavingUtils.get_dirty_content_packages():
        raise RuntimeError(f"Resolve unsaved edits before continuing: {CATALOG}")
    return asset


def create_catalog():
    folder, name = CATALOG.rsplit("/", 1)
    factory = ue.DataAssetFactory()
    factory.set_editor_property("data_asset_class", ue.CharacterAppearanceCatalog)
    asset = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.CharacterAppearanceCatalog, factory)
    if not asset:
        raise RuntimeError(f"Cannot create {CATALOG}")
    return asset


def verify_catalog(asset, expected):
    if comparable(read_catalog(asset)) != comparable(expected):
        raise RuntimeError(f"Catalog readback mismatch: {CATALOG}")


def sync_catalog(mode):
    if mode not in ("check", "apply"):
        raise ValueError("Expected check or apply")
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    validate_definitions()
    expected = resolve_assets(assets)
    asset = load_catalog(assets)
    original = read_catalog(asset) if asset else None
    before = comparable(original) if original else {}
    after = comparable(expected)

    if original:
        extra = before["archetypes"].keys() - after["archetypes"].keys()
        if extra:
            raise ValueError(f"Refusing to remove unlisted archetypes: {sorted(extra)}")
        if None in before["archetypes"].values():
            raise ValueError("Resolve broken catalog mesh references before updating")

    changed = [key for key in after if before.get(key) != after[key]]
    if not changed:
        return "UNCHANGED"
    for key in changed:
        ue.log(f"[Catalog] {key}: {before.get(key)} -> {after[key]}")
    if mode == "check":
        raise RuntimeError(f"{CATALOG} needs {'update' if asset else 'creation'}")

    if not asset:
        asset = create_catalog()
    try:
        for key in changed:
            asset.set_editor_property(key, expected[key])
        verify_catalog(asset, expected)
        if not assets.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError(f"Failed to save {CATALOG}")
    except Exception:
        if original:
            for key in changed:
                asset.set_editor_property(key, original[key])
            verify_catalog(asset, original)
        raise
    return "UPDATED" if original else "CREATED"


def run(mode="check"):
    try:
        result = sync_catalog(mode)
    except Exception as e:
        ue.log_error(f"[Catalog] FAILED: {e}")
        raise
    ue.log(f"[Catalog] {result} {CATALOG} ({len(ARCHETYPES)} archetypes, {len(BODY_PALETTE)} colors)")
    return result


if __name__ == "__main__":
    run(*sys.argv[1:])
