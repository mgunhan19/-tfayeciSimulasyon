import unreal

unreal.log_warning("==================================================")
unreal.log_warning(" POPULATING APARTMENT: CLEAR VISION, ZERO GLUE/FOG")
unreal.log_warning("==================================================")

level_path = "/Game/ThirdPerson/Lvl_ThirdPerson"
world = unreal.EditorLoadingAndSavingUtils.load_map(level_path)
if not world:
    unreal.log_error("Could not load level: " + level_path)
    exit(1)

actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

# 1. Clean up old apartment, emergency, and test actors
all_actors = actor_subsystem.get_all_level_actors()
to_delete = []
for act in all_actors:
    lbl = act.get_actor_label()
    cls = act.get_class().get_name()
    folder = str(act.get_folder_path())
    
    if lbl in ["SM_Cube2", "SM_Cube3", "SM_Cube4", "SM_Cube5"]:
        to_delete.append(act)
    elif lbl.startswith("Apt_") or lbl.startswith("Emergency_") or lbl.startswith("Light_") or lbl.startswith("Station_") or lbl.startswith("Road_") or lbl.startswith("NavArrow_") or "Apartment" in folder or "Emergency" in folder or "FireStation" in folder or "CityRoad" in folder:
        to_delete.append(act)
    elif cls in ["FireActor", "BP_FireActor_C", "CivilianVictim", "ElectricPanelActor", "GasValveActor", "EmergencyMedKitActor", "FireTruckVehicle", "FireStationPole", "NavigationArrow"] or lbl in ["FireActor", "FireActor2", "FireActor3", "BP_FireActor", "CivilianVictim", "ElectricPanel_Foyer", "GasValve_Kitchen", "EmergencyMedKit_LivingRoom", "FireTruck_Engine1", "FireStationPole"] or "Gameplay/Objectives" in folder:
        to_delete.append(act)

for act in to_delete:
    actor_subsystem.destroy_actor(act)

unreal.log_warning(f"Destroyed {len(to_delete)} previous actors.")

# Helper to construct Rotator reliably: in UE Python positional is (roll, pitch, yaw)
# Using explicit keywords guarantees Pitch=0 and horizontal Yaw!
def make_rot(pitch=0.0, yaw=0.0, roll=0.0):
    return unreal.Rotator(pitch=float(pitch), yaw=float(yaw), roll=float(roll))

# 2. Position PlayerStart in Fire Station 2nd floor dormitory
for act in actor_subsystem.get_all_level_actors():
    if act.get_class().get_name() == "PlayerStart":
        act.set_actor_location(unreal.Vector(-4850.0, 0.0, 460.0), False, False)
        act.set_actor_rotation(make_rot(yaw=0.0), False)
        act.set_folder_path("FireStation/Player")
        unreal.log_warning("PlayerStart positioned in Fire Station Dormitory at X=-4850, Y=0, Z=460 facing slide pole.")
        break

# 3. Asset references
cube_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
mat_wood = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/wood.wood")
mat_white = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite")
mat_dark = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/metalDark.metalDark")
mat_window = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/window.window")
mat_carpet = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/carpet.carpet")
mat_carpet_white = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/carpetWhite.carpetWhite")

doorway_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/doorway.doorway")
doorway_open_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/doorwayOpen.doorwayOpen")
door_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/door.door")

bed_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/bedSingle.bedSingle")
pillow_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/pillow.pillow")
cover_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/cover.cover")
cabinet_bed_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/cabinetBed.cabinetBed")
lamp_round_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/lampRoundFloor.lampRoundFloor")
bookcase_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors")
tv_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/televisionModern.televisionModern")
lounge_chair_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/loungeChair.loungeChair")
table_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/table.table")
chair_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/chair.chair")
desk_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/desk.desk")
drawer_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/drawer.drawer")
grill_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Environment/FBX/grill.grill")
hydrant_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body")
truck_mesh = unreal.EditorAssetLibrary.load_asset("/Game/FireSimulation/Vehicle/SM_FireTruck.SM_FireTruck")


civilian_cls = unreal.load_class(None, "/Script/Simulasyon_game.CivilianVictim")
fire_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireActor")
evac_cls = unreal.load_class(None, "/Script/Simulasyon_game.EvacuationZone")
electric_cls = unreal.load_class(None, "/Script/Simulasyon_game.ElectricPanelActor")
gas_cls = unreal.load_class(None, "/Script/Simulasyon_game.GasValveActor")
medkit_cls = unreal.load_class(None, "/Script/Simulasyon_game.EmergencyMedKitActor")
truck_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireTruckVehicle")
pole_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireStationPole")
arrow_cls = unreal.load_class(None, "/Script/Simulasyon_game.NavigationArrow")


def spawn_mesh(label, mesh, loc, rot, scale, folder, mat=None, block=True):
    if not isinstance(mesh, unreal.StaticMesh):
        unreal.log_error(f"Cannot spawn {label}: not a StaticMesh!")
        return None
    actor = actor_subsystem.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot)
    if not actor:
        return None
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    sm = actor.static_mesh_component
    sm.set_static_mesh(mesh)
    sm.set_world_scale3d(scale)
    if mat:
        sm.set_material(0, mat)
    profile = "BlockAll" if block else "NoCollision"
    sm.set_collision_profile_name(profile)
    return actor

# ==================== 1. FLOORS & CEILING ====================
spawn_mesh("Apt_Floor_Interior", cube_mesh, unreal.Vector(400, 0, -10), make_rot(), unreal.Vector(20.0, 16.0, 0.2), "Apartment/Architecture/Floors", mat_wood)
spawn_mesh("Apt_Floor_Street", cube_mesh, unreal.Vector(-1200, 0, -10), make_rot(), unreal.Vector(12.0, 20.0, 0.2), "Emergency/Outside", mat_dark)
spawn_mesh("Apt_Ceiling", cube_mesh, unreal.Vector(400, 0, 305), make_rot(), unreal.Vector(20.0, 16.0, 0.2), "Apartment/Architecture/Floors", mat_white)

# ==================== 2. OUTER PERIMETER WALLS (H = 300cm, Thickness = 25cm) ====================
# A. West / Front Wall (X = -600, Doorway Opening from Y = -61 to Y = +61)
spawn_mesh("Apt_Wall_West_Left", cube_mesh, unreal.Vector(-600, -435, 150), make_rot(), unreal.Vector(0.25, 7.3, 3.0), "Apartment/Architecture/Walls", mat_dark)
spawn_mesh("Apt_Wall_West_Right", cube_mesh, unreal.Vector(-600, 435, 150), make_rot(), unreal.Vector(0.25, 7.3, 3.0), "Apartment/Architecture/Walls", mat_dark)
spawn_mesh("Apt_Wall_West_Lintel", cube_mesh, unreal.Vector(-600, 0, 275), make_rot(), unreal.Vector(0.25, 1.4, 0.5), "Apartment/Architecture/Walls", mat_dark)

# B. East / Back Wall (X = 1400, Solid)
spawn_mesh("Apt_Wall_East", cube_mesh, unreal.Vector(1400, 0, 150), make_rot(), unreal.Vector(0.25, 16.0, 3.0), "Apartment/Architecture/Walls", mat_white)

# C. North Wall (Y = 800, Solid)
spawn_mesh("Apt_Wall_North", cube_mesh, unreal.Vector(400, 800, 150), make_rot(), unreal.Vector(20.0, 0.25, 3.0), "Apartment/Architecture/Walls", mat_white)

# D. South Wall (Y = -800, Solid)
spawn_mesh("Apt_Wall_South", cube_mesh, unreal.Vector(400, -800, 150), make_rot(), unreal.Vector(20.0, 0.25, 3.0), "Apartment/Architecture/Walls", mat_white)

# ==================== 3. INTERIOR PARTITION WALLS ====================
# Central Dividing Wall (X = 400, Passage at Y = 0)
spawn_mesh("Apt_Wall_Center_South", cube_mesh, unreal.Vector(400, -435, 150), make_rot(), unreal.Vector(0.25, 7.3, 3.0), "Apartment/Architecture/Walls", mat_white)
spawn_mesh("Apt_Wall_Center_North", cube_mesh, unreal.Vector(400, 435, 150), make_rot(), unreal.Vector(0.25, 7.3, 3.0), "Apartment/Architecture/Walls", mat_white)
spawn_mesh("Apt_Wall_Center_Lintel", cube_mesh, unreal.Vector(400, 0, 275), make_rot(), unreal.Vector(0.25, 1.4, 0.5), "Apartment/Architecture/Walls", mat_white)

# Living Room & Kitchen Dividing Wall (Y = 100, West of X = 400)
spawn_mesh("Apt_Wall_Living_Kitchen", cube_mesh, unreal.Vector(-250, 100, 150), make_rot(), unreal.Vector(7.0, 0.25, 3.0), "Apartment/Architecture/Walls", mat_white)

# Bedroom & Bathroom Dividing Wall (Y = 0, East of X = 550)
spawn_mesh("Apt_Wall_Bedroom_Bathroom", cube_mesh, unreal.Vector(975, 0, 150), make_rot(), unreal.Vector(8.5, 0.25, 3.0), "Apartment/Architecture/Walls", mat_white)

# Inner Hallway Walls with Door Openings (X = 550)
spawn_mesh("Apt_Wall_Hall_Bed_Lintel", cube_mesh, unreal.Vector(550, 90, 275), make_rot(), unreal.Vector(0.25, 1.4, 0.5), "Apartment/Architecture/Walls", mat_white)
spawn_mesh("Apt_Wall_Hall_Bed_Top", cube_mesh, unreal.Vector(550, 200, 150), make_rot(), unreal.Vector(0.25, 0.8, 3.0), "Apartment/Architecture/Walls", mat_white)
spawn_mesh("Apt_Wall_Hall_Bath_Lintel", cube_mesh, unreal.Vector(550, -90, 275), make_rot(), unreal.Vector(0.25, 1.4, 0.5), "Apartment/Architecture/Walls", mat_white)
spawn_mesh("Apt_Wall_Hall_Bath_Bottom", cube_mesh, unreal.Vector(550, -200, 150), make_rot(), unreal.Vector(0.25, 0.8, 3.0), "Apartment/Architecture/Walls", mat_white)

def attach_actors(child, parent):
    if child and parent:
        child.attach_to_actor(parent, "None", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)

# ==================== 4. DOORS & DOORWAYS: UPRIGHT & HIERARCHICALLY ATTACHED ====================
# Front Door:
front_doorway = spawn_mesh("Apt_Doorway_Front", doorway_open_mesh, unreal.Vector(-588.86, 60.75, 0), make_rot(yaw=90.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)
front_door = spawn_mesh("Apt_Door_Front", door_mesh, unreal.Vector(-588.86, 60.75, 0), make_rot(yaw=140.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)
attach_actors(front_door, front_doorway)

# Hallway Doorway:
hall_doorway = spawn_mesh("Apt_Doorway_Hallway", doorway_open_mesh, unreal.Vector(411.14, 60.75, 0), make_rot(yaw=90.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)

# Bedroom Door:
bed_doorway = spawn_mesh("Apt_Doorway_Bedroom", doorway_open_mesh, unreal.Vector(561.14, 150.75, 0), make_rot(yaw=90.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)
bed_door = spawn_mesh("Apt_Door_Bedroom", door_mesh, unreal.Vector(561.14, 150.75, 0), make_rot(yaw=135.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)
attach_actors(bed_door, bed_doorway)

# Bathroom Door:
bath_doorway = spawn_mesh("Apt_Doorway_Bathroom", doorway_open_mesh, unreal.Vector(561.14, -29.25, 0), make_rot(yaw=90.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)
bath_door = spawn_mesh("Apt_Door_Bathroom", door_mesh, unreal.Vector(561.14, -29.25, 0), make_rot(yaw=45.0), unreal.Vector(0.25, 0.25, 0.25), "Apartment/Architecture/Doors", block=True)
attach_actors(bath_door, bath_doorway)

# Windows
spawn_mesh("Apt_Window_Living1", cube_mesh, unreal.Vector(-350, -800, 150), make_rot(), unreal.Vector(1.5, 0.1, 1.2), "Apartment/Architecture/Windows", mat=mat_window, block=True)
spawn_mesh("Apt_Window_Living2", cube_mesh, unreal.Vector(50, -800, 150), make_rot(), unreal.Vector(1.5, 0.1, 1.2), "Apartment/Architecture/Windows", mat=mat_window, block=True)
spawn_mesh("Apt_Window_Kitchen", cube_mesh, unreal.Vector(-200, 800, 150), make_rot(), unreal.Vector(1.5, 0.1, 1.2), "Apartment/Architecture/Windows", mat=mat_window, block=True)
spawn_mesh("Apt_Window_Bedroom", cube_mesh, unreal.Vector(1400, 450, 150), make_rot(), unreal.Vector(0.1, 1.5, 1.2), "Apartment/Architecture/Windows", mat=mat_window, block=True)
spawn_mesh("Apt_Window_Bathroom", cube_mesh, unreal.Vector(1400, -450, 170), make_rot(), unreal.Vector(0.1, 1.2, 0.9), "Apartment/Architecture/Windows", mat=mat_window, block=True)

# ==================== 5. FURNITURE & PROPS (CLEANLY ALIGNED, ZERO CLIPPING) ====================
# Living Room
spawn_mesh("Apt_TV_Modern", tv_mesh, unreal.Vector(-150, -740, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/LivingRoom", block=True)
spawn_mesh("Apt_Coffee_Table", table_mesh, unreal.Vector(-150, -560, 0), make_rot(yaw=0.0), unreal.Vector(0.18, 0.18, 0.18), "Apartment/Furniture/LivingRoom", block=True)
spawn_mesh("Apt_Carpet_Living", cube_mesh, unreal.Vector(-150, -540, 1), make_rot(yaw=0.0), unreal.Vector(2.5, 2.0, 0.02), "Apartment/Furniture/LivingRoom", mat=mat_carpet, block=False)
spawn_mesh("Apt_Lounge_Chair1", lounge_chair_mesh, unreal.Vector(-260, -460, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/LivingRoom", block=True)
spawn_mesh("Apt_Lounge_Chair2", lounge_chair_mesh, unreal.Vector(-40, -460, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/LivingRoom", block=True)
spawn_mesh("Apt_Lamp_Floor", lamp_round_mesh, unreal.Vector(-500, -720, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/LivingRoom", block=True)
# Bookcase against West Wall (X = -600), faces into room with yaw = -90:
spawn_mesh("Apt_Bookcase_Living", bookcase_mesh, unreal.Vector(-550, -300, 0), make_rot(yaw=-90.0), unreal.Vector(0.22, 0.22, 0.22), "Apartment/Furniture/LivingRoom", block=True)

# Kitchen & Dining
spawn_mesh("Apt_Grill_Stove", grill_mesh, unreal.Vector(-350, 740, 0), make_rot(yaw=180.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Kitchen", block=True)
spawn_mesh("Apt_Kitchen_Desk", desk_mesh, unreal.Vector(-200, 740, 0), make_rot(yaw=180.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Kitchen", block=True)
spawn_mesh("Apt_Kitchen_Drawer", drawer_mesh, unreal.Vector(-50, 740, 0), make_rot(yaw=180.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Kitchen", block=True)
spawn_mesh("Apt_Bookcase_Pantry", bookcase_mesh, unreal.Vector(-550, 500, 0), make_rot(yaw=-90.0), unreal.Vector(0.22, 0.22, 0.22), "Apartment/Furniture/Kitchen", block=True)
spawn_mesh("Apt_Dining_Table", table_mesh, unreal.Vector(-200, 380, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Kitchen", block=True)
spawn_mesh("Apt_Dining_Chair_North", chair_mesh, unreal.Vector(-200, 460, 0), make_rot(yaw=180.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Kitchen", block=True)
spawn_mesh("Apt_Dining_Chair_South", chair_mesh, unreal.Vector(-200, 300, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Kitchen", block=True)

# Bedroom
# Bed head at Y = 760 (against North wall Y=800), foot at Y = 546:
bed_act = spawn_mesh("Apt_Bed_Single", bed_mesh, unreal.Vector(1100, 546.25, 0), make_rot(yaw=0.0), unreal.Vector(0.19, 0.19, 0.19), "Apartment/Furniture/Bedroom", block=True)
pillow_act = spawn_mesh("Apt_Bed_Pillow", pillow_mesh, unreal.Vector(1100, 546.25, 0), make_rot(yaw=0.0), unreal.Vector(0.19, 0.19, 0.19), "Apartment/Furniture/Bedroom", block=False)
cover_act = spawn_mesh("Apt_Bed_Cover", cover_mesh, unreal.Vector(1100, 546.25, 0), make_rot(yaw=0.0), unreal.Vector(0.19, 0.19, 0.19), "Apartment/Furniture/Bedroom", block=False)
attach_actors(pillow_act, bed_act)
attach_actors(cover_act, bed_act)

spawn_mesh("Apt_Nightstand", cabinet_bed_mesh, unreal.Vector(1220, 680, 0), make_rot(yaw=0.0), unreal.Vector(0.22, 0.22, 0.22), "Apartment/Furniture/Bedroom", block=True)
spawn_mesh("Apt_Lamp_Bed", lamp_round_mesh, unreal.Vector(1220, 680, 50), make_rot(yaw=0.0), unreal.Vector(0.12, 0.12, 0.12), "Apartment/Furniture/Bedroom", block=True)
spawn_mesh("Apt_Desk_Bedroom", desk_mesh, unreal.Vector(680, 740, 0), make_rot(yaw=180.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Bedroom", block=True)
spawn_mesh("Apt_Chair_Bedroom", chair_mesh, unreal.Vector(680, 640, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Bedroom", block=True)
spawn_mesh("Apt_Wardrobe", bookcase_mesh, unreal.Vector(1350, 350, 0), make_rot(yaw=90.0), unreal.Vector(0.22, 0.22, 0.22), "Apartment/Furniture/Bedroom", block=True)
spawn_mesh("Apt_Carpet_Bedroom", cube_mesh, unreal.Vector(950, 500, 1), make_rot(yaw=0.0), unreal.Vector(2.2, 1.8, 0.02), "Apartment/Furniture/Bedroom", mat=mat_carpet_white, block=False)

# Bathroom
spawn_mesh("Apt_Vanity_Drawer", drawer_mesh, unreal.Vector(850, -740, 0), make_rot(yaw=0.0), unreal.Vector(0.20, 0.20, 0.20), "Apartment/Furniture/Bathroom", block=True)
spawn_mesh("Apt_Linen_Cabinet", cabinet_bed_mesh, unreal.Vector(650, -740, 0), make_rot(yaw=0.0), unreal.Vector(0.22, 0.22, 0.22), "Apartment/Furniture/Bathroom", block=True)
spawn_mesh("Apt_Mirror_Cabinet", bookcase_mesh, unreal.Vector(1350, -500, 0), make_rot(yaw=90.0), unreal.Vector(0.22, 0.22, 0.22), "Apartment/Furniture/Bathroom", block=True)
spawn_mesh("Apt_Carpet_Bathroom", cube_mesh, unreal.Vector(850, -520, 1), make_rot(yaw=0.0), unreal.Vector(1.6, 1.2, 0.02), "Apartment/Furniture/Bathroom", mat=mat_carpet_white, block=False)

# Outside Props
spawn_mesh("Apt_Hydrant", hydrant_mesh, unreal.Vector(-900, -450, 0), make_rot(yaw=0.0), unreal.Vector(1.0, 1.0, 1.0), "Emergency/Outside", block=True)

# ==================== 6. SUBDUED, CRYSTAL-CLEAR LIGHTING (NO BLINDING BLOWOUT) ====================
def spawn_light(label, loc, color, intensity, radius, folder):
    actor = actor_subsystem.spawn_actor_from_class(unreal.PointLight, loc, make_rot())
    if actor:
        actor.set_actor_label(label)
        actor.set_folder_path(folder)
        comp = actor.point_light_component
        comp.set_light_color(color)
        comp.set_intensity(intensity)
        comp.set_attenuation_radius(radius)
        comp.set_cast_shadows(False)
    return actor

# Gentle, soft indoor lights (250 - 350 lumens, comfortable, warm and completely non-glaring)
spawn_light("Light_LivingRoom", unreal.Vector(-150, -500, 260), unreal.LinearColor(1.0, 0.90, 0.78, 1.0), 350.0, 950.0, "Apartment/Lighting")
spawn_light("Light_Kitchen", unreal.Vector(-200, 500, 260), unreal.LinearColor(0.95, 0.92, 0.88, 1.0), 350.0, 950.0, "Apartment/Lighting")
spawn_light("Light_Bedroom", unreal.Vector(950, 450, 260), unreal.LinearColor(1.0, 0.88, 0.75, 1.0), 280.0, 850.0, "Apartment/Lighting")
spawn_light("Light_Bathroom", unreal.Vector(850, -500, 260), unreal.LinearColor(0.90, 0.92, 0.95, 1.0), 250.0, 800.0, "Apartment/Lighting")
spawn_light("Light_Foyer", unreal.Vector(-450, 0, 260), unreal.LinearColor(0.95, 0.88, 0.80, 1.0), 250.0, 750.0, "Apartment/Lighting")
spawn_light("Light_Street", unreal.Vector(-900, 0, 300), unreal.LinearColor(0.85, 0.88, 0.95, 1.0), 600.0, 1200.0, "Emergency/Outside")

# ==================== 7. ATMOSPHERE: COMPLETE CLARITY & BALANCED EXPOSURE ====================
for act in actor_subsystem.get_all_level_actors():
    cls = act.get_class().get_name()
    if cls == "ExponentialHeightFog":
        comp = act.get_editor_property('component')
        try:
            comp.set_editor_property('enable_volumetric_fog', False)
        except Exception:
            pass
        try:
            comp.set_editor_property('fog_density', 0.012)
            comp.set_editor_property('fog_inscattering_luminance', unreal.LinearColor(0.03, 0.03, 0.035, 1.0))
        except Exception:
            pass
        act.set_actor_hidden_in_game(False)
        unreal.log_warning("ExponentialHeightFog configured for dynamic fire smoke.")
    elif cls == "PostProcessVolume":
        act.set_editor_property('unbound', True)
        settings = act.get_editor_property('settings')
        settings.set_editor_property('override_auto_exposure_method', True)
        settings.set_editor_property('auto_exposure_method', unreal.AutoExposureMethod.AEM_HISTOGRAM)
        # EV100: Min EV 3.0 to Max EV 9.0 prevents blinding white blowout and creates comfortable cinematic contrast
        settings.set_editor_property('override_auto_exposure_bias', True)
        settings.set_editor_property('auto_exposure_bias', -0.5)
        settings.set_editor_property('override_auto_exposure_min_brightness', True)
        settings.set_editor_property('auto_exposure_min_brightness', 3.0)
        settings.set_editor_property('override_auto_exposure_max_brightness', True)
        settings.set_editor_property('auto_exposure_max_brightness', 9.0)
        settings.set_editor_property('override_bloom_intensity', True)
        settings.set_editor_property('bloom_intensity', 0.0)
        act.set_editor_property('settings', settings)
        unreal.log_warning("PostProcessVolume configured with explicit overrides for balanced exposure and zero bloom.")
    elif cls == "DirectionalLight":
        comp = act.get_editor_property('light_component')
        if comp:
            comp.set_editor_property('intensity', 0.8)
            unreal.log_warning("DirectionalLight set to gentle 0.8 lux.")
    elif cls == "SkyLight":
        comp = act.get_editor_property('light_component')
        if comp:
            comp.set_editor_property('intensity', 0.35)
            unreal.log_warning("SkyLight set to 0.35 lux.")

# ==================== 8. GAMEPLAY ACTORS (VICTIMS, FIRES, EVACUATION) ====================
# Evacuation Zone outside
if evac_cls:
    evac = actor_subsystem.spawn_actor_from_class(evac_cls, unreal.Vector(-1000, -350, 0), make_rot())
    if evac:
        evac.set_actor_label("EvacuationZone_Ambulance")
        evac.set_folder_path("Emergency/Outside")
        evac.set_actor_scale3d(unreal.Vector(1.5, 1.5, 1.0))
        unreal.log_warning("Spawned EvacuationZone_Ambulance.")

# Civilian Victim 1: In Bedroom ON the Bed!
if civilian_cls:
    victim_bed = actor_subsystem.spawn_actor_from_class(civilian_cls, unreal.Vector(1022, 652, 45), make_rot(yaw=90.0, roll=90.0))
    if victim_bed:
        victim_bed.set_actor_label("CivilianVictim_Bedroom")
        victim_bed.set_folder_path("Gameplay/Victims")
        unreal.log_warning("Spawned CivilianVictim_Bedroom ON bed.")

    # Civilian Victim 2: In Living Room on Carpet
    victim_living = actor_subsystem.spawn_actor_from_class(civilian_cls, unreal.Vector(-150, -540, 15), make_rot(yaw=90.0, roll=90.0))
    if victim_living:
        victim_living.set_actor_label("CivilianVictim_LivingRoom")
        victim_living.set_folder_path("Gameplay/Victims")
        unreal.log_warning("Spawned CivilianVictim_LivingRoom.")

# Fire Actors
if fire_cls:
    f1 = actor_subsystem.spawn_actor_from_class(fire_cls, unreal.Vector(-350, 740, 45), make_rot())
    if f1:
        f1.set_actor_label("FireActor_Kitchen_Stove")
        f1.set_folder_path("Gameplay/Fires")

    f2 = actor_subsystem.spawn_actor_from_class(fire_cls, unreal.Vector(-150, -740, 35), make_rot())
    if f2:
        f2.set_actor_label("FireActor_LivingRoom_TV")
        f2.set_folder_path("Gameplay/Fires")

    f3 = actor_subsystem.spawn_actor_from_class(fire_cls, unreal.Vector(1220, 680, 35), make_rot())
    if f3:
        f3.set_actor_label("FireActor_Bedroom_Nightstand")
        f3.set_folder_path("Gameplay/Fires")

    f4 = actor_subsystem.spawn_actor_from_class(fire_cls, unreal.Vector(-550, -300, 35), make_rot())
    if f4:
        f4.set_actor_label("FireActor_Hallway_Bookcase")
        f4.set_folder_path("Gameplay/Fires")

    unreal.log_warning("Spawned 4 realistic FireActors across the apartment.")

# ==================== 9. NEW REALISTIC OBJECTIVES (ELECTRIC, GAS, FIRST AID KIT) ====================
# 1. Ana Elektrik Şalter Panosu: Giriş kapısının hemen yanındaki duvarda (Hol)
if electric_cls:
    panel = actor_subsystem.spawn_actor_from_class(electric_cls, unreal.Vector(-585, 80, 140), make_rot(yaw=0.0))
    if panel:
        panel.set_actor_label("ElectricPanel_Foyer")
        panel.set_folder_path("Gameplay/Objectives")
        unreal.log_warning("Spawned ElectricPanel_Foyer at entryway wall.")

# 2. Ana Doğalgaz Vanası: Mutfakta ocağın yanındaki duvarda
if gas_cls:
    valve = actor_subsystem.spawn_actor_from_class(gas_cls, unreal.Vector(-450, 785, 110), make_rot(yaw=-90.0))
    if valve:
        valve.set_actor_label("GasValve_Kitchen")
        valve.set_folder_path("Gameplay/Objectives")
        unreal.log_warning("Spawned GasValve_Kitchen in kitchen.")

# 3. Acil İlk Yardım Çantası: Oturma odasında sehpa üzerinde
if medkit_cls:
    medkit = actor_subsystem.spawn_actor_from_class(medkit_cls, unreal.Vector(-280, -220, 45), make_rot(yaw=0.0))
    if medkit:
        medkit.set_actor_label("EmergencyMedKit_LivingRoom")
        medkit.set_folder_path("Gameplay/Objectives")
        unreal.log_warning("Spawned EmergencyMedKit_LivingRoom in living room.")

# ==================== 9B. FIRE STATION, FIRE TRUCK, SLIDING POLE & ROAD ====================
unreal.log_warning("Building Fire Station, vehicle garage bay, sliding pole, and street...")

# 1. Fire Station Garage & Dormitory Floors
spawn_mesh("Station_Floor_Garage", cube_mesh, unreal.Vector(-4800, 0, -10), make_rot(), unreal.Vector(16.0, 12.0, 0.2), "FireStation/Structure", mat_dark)
spawn_mesh("Station_Floor_Dorm_L", cube_mesh, unreal.Vector(-4800, -320, 390), make_rot(), unreal.Vector(16.0, 5.6, 0.2), "FireStation/Structure", mat_wood)
spawn_mesh("Station_Floor_Dorm_R", cube_mesh, unreal.Vector(-4800, 320, 390), make_rot(), unreal.Vector(16.0, 5.6, 0.2), "FireStation/Structure", mat_wood)
spawn_mesh("Station_Floor_Dorm_Rear", cube_mesh, unreal.Vector(-5200, 0, 390), make_rot(), unreal.Vector(8.0, 2.0, 0.2), "FireStation/Structure", mat_wood)

# Railings around pole opening
spawn_mesh("Station_Railing_L", cube_mesh, unreal.Vector(-4600, -110, 430), make_rot(), unreal.Vector(1.0, 0.1, 0.8), "FireStation/Structure", mat_dark)
spawn_mesh("Station_Railing_R", cube_mesh, unreal.Vector(-4600, 110, 430), make_rot(), unreal.Vector(1.0, 0.1, 0.8), "FireStation/Structure", mat_dark)

# 2. Fire Station Enclosure Walls & Roof
spawn_mesh("Station_Wall_Back", cube_mesh, unreal.Vector(-5600, 0, 350), make_rot(), unreal.Vector(0.3, 12.0, 7.2), "FireStation/Structure", mat_white)
spawn_mesh("Station_Wall_Left", cube_mesh, unreal.Vector(-4800, -600, 350), make_rot(), unreal.Vector(16.0, 0.3, 7.2), "FireStation/Structure", mat_white)
spawn_mesh("Station_Wall_Right", cube_mesh, unreal.Vector(-4800, 600, 350), make_rot(), unreal.Vector(16.0, 0.3, 7.2), "FireStation/Structure", mat_white)
spawn_mesh("Station_Roof", cube_mesh, unreal.Vector(-4800, 0, 710), make_rot(), unreal.Vector(16.0, 12.0, 0.2), "FireStation/Structure", mat_dark)

# 3. Dormitory Props (Beds, Lockers, Dispatch Desk)
spawn_mesh("Station_Bed1", bed_mesh, unreal.Vector(-5100, -350, 400), make_rot(yaw=90.0), unreal.Vector(1.0, 1.0, 1.0), "FireStation/Props")
spawn_mesh("Station_Bed2", bed_mesh, unreal.Vector(-5100, 350, 400), make_rot(yaw=-90.0), unreal.Vector(1.0, 1.0, 1.0), "FireStation/Props")
spawn_mesh("Station_Lockers", bookcase_mesh, unreal.Vector(-5450, -200, 400), make_rot(yaw=0.0), unreal.Vector(1.2, 1.2, 1.2), "FireStation/Props")
spawn_mesh("Station_Desk", desk_mesh, unreal.Vector(-4850, -420, 400), make_rot(yaw=90.0), unreal.Vector(1.1, 1.1, 1.1), "FireStation/Props")

# 4. Soft Comfortable Lighting in Station
spawn_light("Light_Station_Dorm", unreal.Vector(-4900, 0, 580), unreal.LinearColor(1.0, 0.95, 0.85, 1.0), 450.0, 1400.0, "FireStation/Lights")
spawn_light("Light_Station_Garage", unreal.Vector(-4500, 0, 320), unreal.LinearColor(0.9, 0.95, 1.0, 1.0), 550.0, 1500.0, "FireStation/Lights")

# 5. Sliding Pole (Fire Station Pole from 2nd floor to vehicle bay)
if pole_cls:
    pole = actor_subsystem.spawn_actor_from_class(pole_cls, unreal.Vector(-4550, 0, 0), make_rot())
    if pole:
        pole.set_actor_label("FireStationPole")
        pole.set_folder_path("FireStation/Equipment")
        unreal.log_warning("Spawned FireStationPole connecting Dormitory to Garage.")

# 6. Realistic Fire Truck Vehicle in Bay
if truck_cls:
    truck = actor_subsystem.spawn_actor_from_class(truck_cls, unreal.Vector(-4350, 0, 183), make_rot(yaw=0.0))
    if truck:
        truck.set_actor_label("FireTruck_Engine1")
        truck.set_folder_path("FireStation/Vehicle")
        if truck_mesh and hasattr(truck, "truck_mesh") and truck.truck_mesh:
            truck.truck_mesh.set_static_mesh(truck_mesh)
        unreal.log_warning("Spawned FireTruck_Engine1 in vehicle garage bay facing road.")


# 7. City Street from Fire Station to Apartment
road_xs = [-3600, -2800, -2000, -1200]
for idx, rx in enumerate(road_xs):
    spawn_mesh(f"Road_Segment_{idx}", cube_mesh, unreal.Vector(rx, 0, -5), make_rot(), unreal.Vector(8.0, 6.0, 0.1), "CityRoad", mat_dark)
    spawn_mesh(f"Road_Curb_L{idx}", cube_mesh, unreal.Vector(rx, -315, 10), make_rot(), unreal.Vector(8.0, 0.3, 0.2), "CityRoad", mat_white)
    spawn_mesh(f"Road_Curb_R{idx}", cube_mesh, unreal.Vector(rx, 315, 10), make_rot(), unreal.Vector(8.0, 0.3, 0.2), "CityRoad", mat_white)
unreal.log_warning("Constructed 4-segment asphalt city road with curbs.")

# 8. Navigation Waypoint Arrows along Street
if arrow_cls:
    arrow_xs = [-3600, -2600, -1600]
    for idx, ax in enumerate(arrow_xs):
        arrow = actor_subsystem.spawn_actor_from_class(arrow_cls, unreal.Vector(ax, 0, 140), make_rot(yaw=0.0))
        if arrow:
            arrow.set_actor_label(f"NavArrow_Guide_{idx}")
            arrow.set_folder_path("CityRoad/Navigation")
            unreal.log_warning(f"Spawned NavArrow_Guide_{idx} at X={ax}")

# ==================== 10. SAVE LEVEL ====================
unreal.log_warning("Saving populated level...")
saved = unreal.EditorLoadingAndSavingUtils.save_current_level()
unreal.log_warning(f"LEVEL POPULATED AND SAVED RESULT: {saved}")
