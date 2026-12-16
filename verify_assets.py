import unreal

assets_to_test = [
    "/Engine/BasicShapes/Cube.Cube",
    "/Game/FireSimulation/Environment/FBX/doorway.doorway",
    "/Game/FireSimulation/Environment/FBX/doorwayOpen.doorwayOpen",
    "/Game/FireSimulation/Environment/FBX/door.door",
    "/Game/FireSimulation/Environment/FBX/window.window",
    "/Game/FireSimulation/Environment/FBX/bedSingle.bedSingle",
    "/Game/FireSimulation/Environment/FBX/pillow.pillow",
    "/Game/FireSimulation/Environment/FBX/cover.cover",
    "/Game/FireSimulation/Environment/FBX/cabinetBed.cabinetBed",
    "/Game/FireSimulation/Environment/FBX/lamp.lamp",
    "/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor",
    "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors",
    "/Game/FireSimulation/Environment/FBX/televisionModern.televisionModern",
    "/Game/FireSimulation/Environment/FBX/loungeChair.loungeChair",
    "/Game/FireSimulation/Environment/FBX/table.table",
    "/Game/FireSimulation/Environment/FBX/carpet.carpet",
    "/Game/FireSimulation/Environment/FBX/carpetWhite.carpetWhite",
    "/Game/FireSimulation/Environment/FBX/chair.chair",
    "/Game/FireSimulation/Environment/FBX/desk.desk",
    "/Game/FireSimulation/Environment/FBX/drawer.drawer",
    "/Game/FireSimulation/Environment/FBX/grill.grill",
    "/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body",
    "/Game/FireSimulation/Environment/FBX/wood.wood",
    "/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite",
    "/Game/FireSimulation/Environment/FBX/metalDark.metalDark",
]

for path in assets_to_test:
    obj = unreal.EditorAssetLibrary.load_asset(path)
    if not obj:
        unreal.log_error("FAILED to load asset: " + path)
    else:
        unreal.log("OK: " + path)

unreal.log("Asset verification complete.")
