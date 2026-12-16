import unreal

"""
Tum 5 itfaiye & kurtarma senaryosu icin ayri .umap level dosyalarini
/Game/FireSimulation/Levels/ klasorunde tek seferde olusturur,
her birine ozgun asset/prop, yangin odagi, kazazede ve atmosfer yerlestirip kaydeder.
"""

BASE_LEVEL = "/Game/ThirdPerson/Lvl_ThirdPerson"
LEVELS_DIR = "/Game/FireSimulation/Levels"

actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_lib = unreal.EditorAssetLibrary

def rot(pitch=0.0, yaw=0.0, roll=0.0):
    return unreal.Rotator(pitch=float(pitch), yaw=float(yaw), roll=float(roll))

def vec(x, y, z):
    return unreal.Vector(float(x), float(y), float(z))

def col(r, g, b, a=1.0):
    return unreal.LinearColor(float(r), float(g), float(b), float(a))

def load_mesh(path):
    return asset_lib.load_asset(path)

def load_mat(path):
    return asset_lib.load_asset(path) if path else None

def spawn_prop(label, mesh_path, mat_path, loc, r, scale, folder, block=False, light=None):
    mesh = load_mesh(mesh_path)
    if not isinstance(mesh, unreal.StaticMesh):
        unreal.log_warning(f"Prop mesh missing: {mesh_path}")
        return None
    act = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc, r)
    if not act:
        return None
    act.set_actor_label(label)
    act.set_folder_path(folder)
    sm = act.static_mesh_component
    sm.set_static_mesh(mesh)
    sm.set_world_scale3d(scale)
    mat = load_mat(mat_path)
    if mat:
        sm.set_material(0, mat)
    sm.set_collision_profile_name("BlockAll" if block else "NoCollision")

    if light:
        l_col, l_int, l_rad, l_off = light
        pl = actor_sub.spawn_actor_from_class(unreal.PointLight, vec(loc.x + l_off[0], loc.y + l_off[1], loc.z + l_off[2]), rot())
        if pl:
            pl.set_actor_label(label + "_Light")
            pl.set_folder_path(folder + "/Lights")
            lc = pl.point_light_component
            lc.set_light_color(l_col)
            lc.set_intensity(float(l_int))
            lc.set_attenuation_radius(float(l_rad))
            lc.set_cast_shadows(False)
    return act


SCENARIOS = [
    {
        "name": "Lvl_Scenario01_KitchenFire",
        "dir_light": 1.35, "sky_light": 0.65, "fog_density": 0.012,
        "gas_countdown": 150.0, "elec_delay": 135.0,
        "medkit_loc": (-280, -220, 45),
        "props": [
            ("S1_Kitchen_FryerStation", "/Game/FireSimulation/Environment/FBX/grill.grill", "", (-260, 750, 0), (0, 180, 0), (0.22, 0.22, 0.22), False, (col(1.0, 0.42, 0.08), 3200, 650, (0, 0, 120))),
            ("S1_Kitchen_OilDrum1", "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-510, 710, 0), (0, 0, 0), (0.55, 0.55, 0.60), False, None),
            ("S1_Kitchen_OilDrum2", "/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-510, 640, 0), (0, 35, 0), (0.50, 0.50, 0.55), False, None),
            ("S1_Kitchen_FallenChair", "/Game/FireSimulation/Environment/FBX/chair.chair", "", (-120, 430, 18), (85, 40, 15), (0.20, 0.20, 0.20), False, None),
            ("S1_Outside_Hydrant", "/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body", "/Game/FireSimulation/Models/M_FireRed.M_FireRed", (-860, 240, 0), (0, 0, 0), (1.05, 1.05, 1.05), True, None),
        ],
        "fires": [
            ("FireActor_Kitchen_Stove", (-350, 740, 45), 95.0),
            ("FireActor_Kitchen_Counter", (-170, 740, 40), 78.0),
            ("FireActor_LivingRoom_TV", (-150, -740, 35), 75.0),
            ("FireActor_Hallway_Bookcase", (-550, -300, 35), 65.0),
        ],
        "victims": [
            ("CivilianVictim_LivingRoom", (-150, -540, 25), (0, 90, 0), 1),
            ("CivilianVictim_Bedroom", (1022, 652, 55), (0, 90, 0), 0),
        ],
    },
    {
        "name": "Lvl_Scenario02_ElectricalServerRoom",
        "dir_light": 0.75, "sky_light": 0.35, "fog_density": 0.013,
        "gas_countdown": 180.0, "elec_delay": 75.0,
        "medkit_loc": (120, -180, 45),
        "props": [
            ("S2_ServerRack_South_0", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (-420, -735, 0), (0, 0, 0), (0.24, 0.24, 0.25), False, (col(1.0, 0.15, 0.15), 2400, 600, (0, 0, 130))),
            ("S2_ServerRack_South_1", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (-290, -735, 0), (0, 0, 0), (0.24, 0.24, 0.25), False, None),
            ("S2_ServerRack_South_2", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (-160, -735, 0), (0, 0, 0), (0.24, 0.24, 0.25), False, (col(0.15, 0.65, 1.0), 2400, 600, (0, 0, 130))),
            ("S2_ServerRack_South_3", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (-30, -735, 0), (0, 0, 0), (0.24, 0.24, 0.25), False, None),
            ("S2_UPS_Cabinet_1", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (1260, 340, 0), (0, -90, 0), (0.25, 0.25, 0.26), False, (col(0.2, 0.7, 1.0), 2600, 600, (0, 0, 130))),
            ("S2_UPS_Cabinet_2", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (1260, 520, 0), (0, -90, 0), (0.25, 0.25, 0.26), False, (col(1.0, 0.25, 0.1), 2600, 600, (0, 0, 130))),
            ("S2_CableTray_Floor", "/Engine/BasicShapes/Cube.Cube", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-220, -400, 3), (0, 0, 0), (5.2, 0.35, 0.05), False, None),
            ("S2_TechDesk_1", "/Game/FireSimulation/Environment/FBX/desk.desk", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (150, -520, 0), (0, 90, 0), (0.22, 0.22, 0.22), False, None),
            ("S2_TechMonitor_1", "/Game/FireSimulation/Environment/FBX/televisionModern.televisionModern", "", (150, -520, 76), (0, 90, 0), (0.16, 0.16, 0.16), False, None),
        ],
        "fires": [
            ("FireActor_ServerRack_West", (-410, -680, 45), 92.0),
            ("FireActor_ServerRack_East", (-50, -680, 45), 84.0),
            ("FireActor_Hallway_Breaker", (-520, -260, 35), 75.0),
            ("FireActor_Kitchen_Switchboard", (-340, 720, 40), 78.0),
            ("FireActor_Bedroom_UPS", (1200, 520, 40), 90.0),
        ],
        "victims": [
            ("CivilianVictim_TechHall", (20, -380, 25), (0, -45, 0), 1),
            ("CivilianVictim_ServerBack", (920, 560, 25), (0, 180, 0), 0),
        ],
    },
    {
        "name": "Lvl_Scenario03_GasLeakEmergency",
        "dir_light": 1.05, "sky_light": 0.50, "fog_density": 0.015,
        "gas_countdown": 85.0, "elec_delay": 130.0,
        "medkit_loc": (-300, 340, 45),
        "props": [
            ("S3_GasPipe_MainNorth", "/Engine/BasicShapes/Cylinder.Cylinder", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-220, 775, 130), (90, 0, 0), (0.16, 0.16, 5.2), False, (col(1.0, 0.78, 0.10), 2800, 700, (0, 0, 20))),
            ("S3_GasPipe_Riser", "/Engine/BasicShapes/Cylinder.Cylinder", "/Game/FireSimulation/Models/M_SteelChrome.M_SteelChrome", (-470, 770, 110), (0, 0, 0), (0.22, 0.22, 2.2), False, None),
            ("S3_GasCylinder_1", "/Game/FireSimulation/Models/Extinguisher_Tank.Extinguisher_Tank", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-530, 730, 0), (0, 0, 0), (1.8, 1.8, 1.8), False, None),
            ("S3_GasCylinder_2", "/Game/FireSimulation/Models/Extinguisher_Tank.Extinguisher_Tank", "/Game/FireSimulation/Models/M_FireRed.M_FireRed", (-530, 670, 0), (0, 0, 0), (1.8, 1.8, 1.8), False, None),
            ("S3_Street_HazardBarrel1", "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-820, -180, 0), (0, 0, 0), (0.75, 0.75, 0.85), False, (col(1.0, 0.65, 0.05), 3000, 700, (0, 0, 120))),
            ("S3_Street_HazardBarrel2", "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-820, 180, 0), (0, 0, 0), (0.75, 0.75, 0.85), False, (col(1.0, 0.65, 0.05), 3000, 700, (0, 0, 120))),
        ],
        "fires": [
            ("FireActor_GasManifold_Kitchen", (-390, 740, 45), 98.0),
            ("FireActor_Kitchen_Entry", (-80, 640, 35), 82.0),
            ("FireActor_LivingRoom_Spark", (-220, -680, 35), 75.0),
            ("FireActor_Bedroom_Pipe", (1150, 680, 35), 78.0),
        ],
        "victims": [
            ("CivilianVictim_KitchenFloor", (-140, 340, 25), (0, -90, 0), 1),
            ("CivilianVictim_BedroomGas", (1022, 652, 55), (0, 90, 0), 0),
        ],
    },
    {
        "name": "Lvl_Scenario04_WarehouseChemical",
        "dir_light": 0.90, "sky_light": 0.42, "fog_density": 0.015,
        "gas_countdown": 140.0, "elec_delay": 115.0,
        "medkit_loc": (650, -260, 45),
        "props": [
            ("S4_ChemBarrel_A1", "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle", "/Game/FireSimulation/Models/M_FireRed.M_FireRed", (-440, -680, 0), (0, 0, 0), (0.85, 0.85, 0.90), False, None),
            ("S4_ChemBarrel_A2", "/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-360, -700, 0), (0, 25, 0), (0.85, 0.85, 0.90), False, None),
            ("S4_ChemBarrel_A3", "/Game/FireSimulation/Models/Barrel_Lower.Barrel_Lower", "/Game/FireSimulation/Models/M_FireRed.M_FireRed", (-280, -680, 0), (0, -15, 0), (0.85, 0.85, 0.90), False, (col(1.0, 0.30, 0.05), 3200, 700, (0, 0, 120))),
            ("S4_ChemBarrel_B1", "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-380, 680, 0), (0, 0, 0), (0.85, 0.85, 0.90), False, None),
            ("S4_ChemBarrel_B2", "/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper", "/Game/FireSimulation/Models/M_FireRed.M_FireRed", (-290, 680, 0), (0, 50, 0), (0.85, 0.85, 0.90), False, None),
            ("S4_ChemBarrel_B3", "/Game/FireSimulation/Models/Barrel_Lower.Barrel_Lower", "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal", (-210, 680, 0), (0, 0, 0), (0.85, 0.85, 0.90), False, None),
            ("S4_TireStack_1", "/Game/FireSimulation/Environment/FBX/wheel_frontLeft.wheel_frontLeft", "/Game/FireSimulation/Models/M_RubberBlack.M_RubberBlack", (780, -620, 20), (90, 0, 0), (0.85, 0.85, 0.85), False, None),
            ("S4_TireStack_2", "/Game/FireSimulation/Environment/FBX/wheel_frontLeft.wheel_frontLeft", "/Game/FireSimulation/Models/M_RubberBlack.M_RubberBlack", (860, -640, 20), (90, 40, 0), (0.85, 0.85, 0.85), False, None),
            ("S4_WarehouseRack_East", "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors", "/Game/FireSimulation/Environment/FBX/wood.wood", (1290, -450, 0), (0, -90, 0), (0.28, 0.28, 0.28), False, None),
            ("S4_ChemBarrel_C1", "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle", "/Game/FireSimulation/Models/M_FireRed.M_FireRed", (1180, 620, 0), (0, 0, 0), (0.85, 0.85, 0.90), False, (col(1.0, 0.25, 0.05), 3000, 700, (0, 0, 120))),
            ("S4_ChemBarrel_C2", "/Game/FireSimulation/Models/Barrel_Upper.Barrel_Upper", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (1180, 520, 0), (0, 0, 0), (0.85, 0.85, 0.90), False, None),
            ("S4_Outside_IndHydrant", "/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-840, -240, 0), (0, 0, 0), (1.15, 1.15, 1.15), True, None),
        ],
        "fires": [
            ("FireActor_Depot_SouthBarrels", (-360, -660, 45), 95.0),
            ("FireActor_Depot_EntryCrate", (-520, -280, 35), 78.0),
            ("FireActor_Depot_SolventNorth", (-300, 660, 45), 92.0),
            ("FireActor_Depot_CenterPassage", (210, 160, 30), 74.0),
            ("FireActor_Depot_TireBay", (820, -620, 35), 86.0),
            ("FireActor_Depot_EastBarrels", (1150, 580, 45), 95.0),
        ],
        "victims": [
            ("CivilianVictim_Worker1", (-110, -440, 25), (0, 45, 0), 1),
            ("CivilianVictim_Worker2", (960, 420, 25), (0, -120, 0), 0),
        ],
    },
    {
        "name": "Lvl_Scenario05_NightMultiVictim",
        "dir_light": 0.18, "sky_light": 0.14, "fog_density": 0.018,
        "gas_countdown": 135.0, "elec_delay": 110.0,
        "medkit_loc": (-280, -220, 45),
        "props": [
            ("S5_FloodlightTower_Left", "/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-790, -210, 0), (0, 0, 0), (0.28, 0.28, 0.34), False, (col(0.95, 0.97, 1.0), 8500, 1100, (0, 0, 190))),
            ("S5_FloodlightTower_Right", "/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor", "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow", (-790, 210, 0), (0, 0, 0), (0.28, 0.28, 0.34), False, (col(0.95, 0.97, 1.0), 8500, 1100, (0, 0, 190))),
            ("S5_SupportAmbulance_Body", "/Game/FireSimulation/Environment/FBX/body.body", "/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite", (-1180, -480, 12), (0, 25, 0), (0.85, 0.85, 0.85), True, (col(0.15, 0.55, 1.0), 7000, 1000, (0, 0, 160))),
            ("S5_Debris_FallenDoor", "/Game/FireSimulation/Environment/FBX/door.door", "/Game/FireSimulation/Environment/FBX/wood.wood", (-320, -150, 10), (86, 25, 0), (0.20, 0.20, 0.20), False, None),
            ("S5_Debris_OverturnedTable", "/Game/FireSimulation/Environment/FBX/table.table", "/Game/FireSimulation/Environment/FBX/wood.wood", (690, 240, 22), (75, -35, 15), (0.18, 0.18, 0.18), False, None),
            ("S5_Debris_FallenChair", "/Game/FireSimulation/Environment/FBX/chair.chair", "", (780, -260, 16), (85, 110, 0), (0.20, 0.20, 0.20), False, None),
        ],
        "fires": [
            ("FireActor_Night_Hallway", (-530, -290, 35), 90.0),
            ("FireActor_Night_LivingRoom", (-160, -730, 35), 95.0),
            ("FireActor_Night_Kitchen", (-360, 740, 45), 92.0),
            ("FireActor_Night_Bedroom", (1220, 670, 35), 85.0),
            ("FireActor_Night_Bathroom", (740, -680, 30), 82.0),
        ],
        "victims": [
            ("CivilianVictim_Night_Living", (-150, -540, 25), (0, 90, 0), 1),
            ("CivilianVictim_Night_Bedroom", (1022, 652, 55), (0, 90, 0), 0),
            ("CivilianVictim_Night_Bath", (940, -480, 25), (0, -90, 0), 1),
        ],
    },
]


def main():
    if not asset_lib.does_directory_exist(LEVELS_DIR):
        asset_lib.make_directory(LEVELS_DIR)

    fire_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireActor")
    vic_cls = unreal.load_class(None, "/Script/Simulasyon_game.CivilianVictim")

    for sc in SCENARIOS:
        target_pkg = f"{LEVELS_DIR}/{sc['name']}"
        unreal.log_warning(f"=== BUILDING LEVEL (FULL OFPA SAVE_MAP): {target_pkg} ===")

        if asset_lib.does_asset_exist(target_pkg):
            asset_lib.delete_asset(target_pkg)

        # Ana haritayi TUM ExternalActors (Itfaiye Merkezi, Yol, Apartman, Isiklar, Gokyuzu) ile yukle!
        world = unreal.EditorLoadingAndSavingUtils.load_map(BASE_LEVEL)
        if not world:
            unreal.log_error(f"Failed to load base map {BASE_LEVEL}")
            continue

        # 1. Eski yangin, kazazede ve onceki senaryo proplarini temizle
        all_actors = actor_sub.get_all_level_actors()
        unreal.log_warning(f"Loaded base map actors: {len(all_actors)}")
        for act in all_actors:
            cls = act.get_class().get_name()
            lbl = act.get_actor_label()
            if cls in ("FireActor", "CivilianVictim") or lbl.startswith(("S1_", "S2_", "S3_", "S4_", "S5_")):
                actor_sub.destroy_actor(act)
            elif cls == "DirectionalLight":
                lc = act.get_editor_property("light_component")
                if lc:
                    lc.set_editor_property("intensity", float(sc["dir_light"]))
            elif cls == "SkyLight":
                lc = act.get_editor_property("light_component")
                if lc:
                    lc.set_editor_property("intensity", float(sc["sky_light"]))
            elif cls == "ExponentialHeightFog":
                fc = act.get_editor_property("component")
                if fc:
                    fc.set_editor_property("fog_density", float(sc["fog_density"]))
            elif cls == "EmergencyMedKitActor":
                mx, my, mz = sc["medkit_loc"]
                act.set_actor_location(vec(mx, my, mz), False, False)

        # 2. Senaryoya ozgu prop & isiklari yerlestir
        for (lbl, mpath, matp, lxyz, rpyr, sxyz, blk, lgt) in sc["props"]:
            spawn_prop(lbl, mpath, matp, vec(*lxyz), rot(*rpyr), vec(*sxyz), "Scenario/Props", blk, lgt)

        # 3. Senaryoya ozgu yangin odaklari
        for (flbl, fxyz, fint) in sc["fires"]:
            if fire_cls:
                fa = actor_sub.spawn_actor_from_class(fire_cls, vec(*fxyz), rot())
                if fa:
                    fa.set_actor_label(flbl)
                    fa.set_folder_path("Scenario/Fires")
                    try:
                        fa.set_editor_property("current_intensity", float(fint))
                    except Exception:
                        pass

        # 4. Senaryoya ozgu mahsur kazazedeler
        for (vlbl, vxyz, vrot, voutfit) in sc["victims"]:
            if vic_cls:
                va = actor_sub.spawn_actor_from_class(vic_cls, vec(*vxyz), rot(*vrot))
                if va:
                    va.set_actor_label(vlbl)
                    va.set_folder_path("Scenario/Victims")
                    try:
                        va.set_editor_property("outfit_style", int(voutfit))
                    except Exception:
                        pass

        # Save As (save_map) ile TUM dunyayi ve ExternalActors klasorunu hedef level'e eksiksiz kaydet!
        saved = unreal.EditorLoadingAndSavingUtils.save_map(world, target_pkg)
        final_count = len(actor_sub.get_all_level_actors())
        unreal.log_warning(f"SAVED {target_pkg}: {saved} (TotalActors={final_count}, Props={len(sc['props'])}, Fires={len(sc['fires'])}, Victims={len(sc['victims'])})")

    unreal.log_warning("=== ALL 5 SCENARIO LEVELS BUILT SUCCESSFULLY ===")


if __name__ == "__main__":
    main()
