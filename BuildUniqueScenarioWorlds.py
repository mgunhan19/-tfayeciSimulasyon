import os
import unreal

"""
1) Indirilen 9 Poly Haven CC0 gercekci 3D modeli (.gltf) + Cat_Meow.wav sesini UE 5.8'e import eder.
2) 6 OZGUN HARITAYI olusturur:
   - Her 5 senaryoda Itfaiye Merkezi cikisi + guzergah yolu + yesil yonlendirme oklari (NavigationArrow)
     ve gercekci itfaiye araci (FireTruck_Engine1) ile olay yerine surus bulunur!
   - Her senaryo kendi gercekci CC0 3D modelleri ve atmosferiyle duzenlenir.
   - Ilk yardim cantasi hicbir senaryoda yoktur; yanginlarda aractan [R] ile hortum cekilir.
"""

LEVELS_DIR = "/Game/FireSimulation/Levels"
IMPORT_ROOT = "/Game/FireSimulation/ImportedAssets"
SOURCE_DIR = r"C:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\ImportedAssets\Source"
CAT_WAV_SRC = r"C:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Audio\Cat_Meow.wav"
BASE_APT_LEVEL = "/Game/ThirdPerson/Lvl_ThirdPerson"

actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_lib = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

CUBE = "/Engine/BasicShapes/Cube.Cube"
CYL = "/Engine/BasicShapes/Cylinder.Cylinder"
SPH = "/Engine/BasicShapes/Sphere.Sphere"
CONE = "/Engine/BasicShapes/Cone.Cone"

MAT_DARK = "/Game/FireSimulation/Environment/FBX/metalDark.metalDark"
MAT_WOOD = "/Game/FireSimulation/Environment/FBX/wood.wood"
MAT_WHITE = "/Game/FireSimulation/Environment/FBX/paintWhite.paintWhite"
MAT_GREEN = "/Game/FireSimulation/Environment/FBX/paintGreen.paintGreen"
MAT_RED = "/Game/FireSimulation/Environment/FBX/paintRed.paintRed"
MAT_YELLOW = "/Game/FireSimulation/Models/M_HazardYellow.M_HazardYellow"
MAT_STEEL = "/Game/FireSimulation/Models/M_DarkMetal.M_DarkMetal"
MAT_CHROME = "/Game/FireSimulation/Models/M_SteelChrome.M_SteelChrome"
MAT_FIRERED = "/Game/FireSimulation/Models/M_FireRed.M_FireRed"


def v(x, y, z):
    return unreal.Vector(float(x), float(y), float(z))


def r(pitch=0.0, yaw=0.0, roll=0.0):
    return unreal.Rotator(pitch=float(pitch), yaw=float(yaw), roll=float(roll))


def c(red, green, blue, alpha=1.0):
    return unreal.LinearColor(float(red), float(green), float(blue), float(alpha))


def import_cc0_assets():
    if asset_lib.does_directory_exist(IMPORT_ROOT) and len(asset_lib.list_assets(IMPORT_ROOT, recursive=True)) > 15:
        unreal.log_warning("CC0 assets already imported — skipping re-import.")
        return
    unreal.log_warning("=== IMPORTING CC0 POLY HAVEN 3D MODELS & CAT AUDIO ===")
    tasks = []

    if os.path.exists(CAT_WAV_SRC) and not asset_lib.does_asset_exist("/Game/FireSimulation/Audio/Cat_Meow"):
        t = unreal.AssetImportTask()
        t.filename = CAT_WAV_SRC
        t.destination_path = "/Game/FireSimulation/Audio"
        t.destination_name = "Cat_Meow"
        t.automated = True
        t.save = True
        t.replace_existing = True
        tasks.append(t)

    if os.path.isdir(SOURCE_DIR):
        for folder in os.listdir(SOURCE_DIR):
            fdir = os.path.join(SOURCE_DIR, folder)
            if not os.path.isdir(fdir):
                continue
            dest_pkg_dir = f"{IMPORT_ROOT}/{folder}"
            # Zaten import edilmisse atla
            if asset_lib.does_directory_exist(dest_pkg_dir) and len(asset_lib.list_assets(dest_pkg_dir, recursive=False)) > 0:
                continue
            for fn in os.listdir(fdir):
                if fn.lower().endswith(".gltf") or fn.lower().endswith(".glb"):
                    t = unreal.AssetImportTask()
                    t.filename = os.path.join(fdir, fn)
                    t.destination_path = dest_pkg_dir
                    t.automated = True
                    t.save = True
                    t.replace_existing = True
                    tasks.append(t)
                    break

    if tasks:
        asset_tools.import_asset_tasks(tasks)
        unreal.log_warning(f"Imported {len(tasks)} CC0 asset packages!")


def find_imported_mesh(folder_name):
    dest_dir = f"{IMPORT_ROOT}/{folder_name}"
    if not asset_lib.does_directory_exist(dest_dir):
        return None
    for ap in asset_lib.list_assets(dest_dir, recursive=True):
        obj = asset_lib.load_asset(ap)
        if isinstance(obj, unreal.StaticMesh):
            return ap.split(".")[0] + "." + obj.get_name()
    return None


def spawn_mesh(label, mesh_path, mat_path, loc, rot_val, scale_val, folder, block=True):
    if not mesh_path:
        return None
    mesh = asset_lib.load_asset(mesh_path)
    if not isinstance(mesh, unreal.StaticMesh):
        return None
    act = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot_val)
    if not act:
        return None
    act.set_actor_label(label)
    act.set_folder_path(folder)
    sm = act.static_mesh_component
    sm.set_static_mesh(mesh)
    sm.set_world_scale3d(scale_val)
    if mat_path:
        mat = asset_lib.load_asset(mat_path)
        if mat:
            sm.set_material(0, mat)
    sm.set_collision_profile_name("BlockAll" if block else "NoCollision")
    return act


def spawn_point_light(label, loc, color, intensity, radius, folder):
    pl = actor_sub.spawn_actor_from_class(unreal.PointLight, loc, r())
    if pl:
        pl.set_actor_label(label)
        pl.set_folder_path(folder)
        lc = pl.point_light_component
        lc.set_light_color(color)
        try:
            lc.set_intensity_units(unreal.LightUnits.CANDELAS)
        except Exception:
            pass
        lc.set_intensity(float(intensity))
        lc.set_attenuation_radius(float(radius))
        lc.set_cast_shadows(False)
    return pl


def setup_base_lighting(sun_pitch, sun_yaw, sun_intensity, sun_color, sky_intensity, fog_density, fog_color):
    dl = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, v(0, 0, 1200), r(sun_pitch, sun_yaw, 0))
    if dl:
        dl.set_actor_label("Env_SunLight")
        dl.set_folder_path("Environment/Lighting")
        dl.light_component.set_intensity(float(sun_intensity))
        dl.light_component.set_light_color(sun_color)

    actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, v(0, 0, 0), r())

    sl = actor_sub.spawn_actor_from_class(unreal.SkyLight, v(0, 0, 800), r())
    if sl:
        sl.set_actor_label("Env_SkyLight")
        sl.set_folder_path("Environment/Lighting")
        sl.light_component.set_intensity(float(sky_intensity))

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, v(0, 0, 200), r())
    if fog:
        fog.set_actor_label("Env_Fog")
        fog.set_folder_path("Environment/Lighting")
        fog.component.set_editor_property("fog_density", float(fog_density))
        fog.component.set_editor_property("fog_inscattering_luminance", fog_color)

    ppv = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, v(0, 0, 0), r())
    if ppv:
        ppv.set_actor_label("Env_PostProcess")
        ppv.set_folder_path("Environment/Lighting")
        ppv.set_editor_property("unbound", True)
        settings = ppv.get_editor_property("settings")
        settings.set_editor_property("override_auto_exposure_method", True)
        settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
        settings.set_editor_property("override_auto_exposure_min_brightness", True)
        settings.set_editor_property("auto_exposure_min_brightness", 0.45)
        settings.set_editor_property("override_auto_exposure_max_brightness", True)
        settings.set_editor_property("auto_exposure_max_brightness", 8.5)
        settings.set_editor_property("override_auto_exposure_bias", True)
        settings.set_editor_property("auto_exposure_bias", -0.35)
        settings.set_editor_property("override_bloom_intensity", True)
        settings.set_editor_property("bloom_intensity", 0.12)
        settings.set_editor_property("override_bloom_threshold", True)
        settings.set_editor_property("bloom_threshold", 1.85)
        ppv.set_editor_property("settings", settings)


def build_fire_station_and_route(road_mat, curb_mat, end_x=-1100.0):
    """Her senaryoda ortak 2 katli Itfaiye Istasyonu (ust kat hazirlik odasi + iniş diregi/borusu + alternatif merdiven rampasi + garaj) + engelsiz genis surus yolu + yesil yonlendirme oklari!"""
    # 1. Itfaiye Istasyonu Alt Kat Garaj (X=-10450..-9150, Z=0..420)
    spawn_mesh("Station_GarageFloor", CUBE, MAT_DARK, v(-9800, 0, -10), r(), v(13.5, 11.0, 0.2), "DispatchStation", True)
    spawn_mesh("Station_BackWall", CUBE, MAT_WHITE, v(-10450, 0, 420), r(), v(0.4, 11.0, 8.6), "DispatchStation", True)
    spawn_mesh("Station_LeftWall", CUBE, MAT_WHITE, v(-9800, -540, 420), r(), v(13.5, 0.4, 8.6), "DispatchStation", True)
    spawn_mesh("Station_RightWall", CUBE, MAT_WHITE, v(-9800, 540, 420), r(), v(13.5, 0.4, 8.6), "DispatchStation", True)

    # 2. Ust Kat Hazirlik / Yatak Odasi Zemini (Z=420) — direk boslugu (-9860, -260) etrafinda guvenli platform!
    spawn_mesh("Station_UpperFloor_Main", CUBE, MAT_WOOD, v(-9980, 140, 420), r(), v(9.0, 7.6, 0.22), "DispatchStation", True)
    spawn_mesh("Station_UpperFloor_Back", CUBE, MAT_WOOD, v(-10220, -340, 420), r(), v(4.2, 3.8, 0.22), "DispatchStation", True)
    spawn_mesh("Station_Roof", CUBE, MAT_FIRERED, v(-9800, 0, 860), r(), v(13.8, 11.4, 0.3), "DispatchStation", True)
    # Ust kat aydinlatma & garaj aydinlatmasi (fiziksel Candelas — goz almayan sicak aydinlatma)
    spawn_point_light("Station_UpperLight", v(-9950, -150, 760), c(1.0, 0.92, 0.78), 55.0, 1100.0, "DispatchStation")
    spawn_point_light("Station_GarageLight", v(-9600, 0, 360), c(1.0, 0.95, 0.85), 68.0, 1200.0, "DispatchStation")

    # Ust Kat Nobet Odasi Yataklari ve Mobilyalari (her senaryo yataktan kalkma ile baslar!)
    BED_MESH = "/Game/FireSimulation/Environment/FBX/bedSingle.bedSingle"
    PILLOW_MESH = "/Game/FireSimulation/Environment/FBX/pillow.pillow"
    COVER_MESH = "/Game/FireSimulation/Environment/FBX/cover.cover"
    NIGHTSTAND_MESH = "/Game/FireSimulation/Environment/FBX/cabinetBed.cabinetBed"
    LOCKER_MESH = "/Game/FireSimulation/Environment/FBX/bookcaseClosedDoors.bookcaseClosedDoors"
    spawn_mesh("Station_Bed1", BED_MESH, None, v(-10260, 40, 431), r(0, 90, 0), v(0.22, 0.22, 0.22), "DispatchStation/Dormitory", True)
    spawn_mesh("Station_Bed1_Pillow", PILLOW_MESH, None, v(-10260, 40, 431), r(0, 90, 0), v(0.22, 0.22, 0.22), "DispatchStation/Dormitory", False)
    spawn_mesh("Station_Bed1_Cover", COVER_MESH, None, v(-10260, 40, 431), r(0, 90, 0), v(0.22, 0.22, 0.22), "DispatchStation/Dormitory", False)
    spawn_mesh("Station_Bed2", BED_MESH, None, v(-10260, 310, 431), r(0, 90, 0), v(0.22, 0.22, 0.22), "DispatchStation/Dormitory", True)
    spawn_mesh("Station_Nightstand", NIGHTSTAND_MESH, None, v(-10340, 175, 431), r(0, 0, 0), v(0.22, 0.22, 0.22), "DispatchStation/Dormitory", True)
    spawn_mesh("Station_Lockers", LOCKER_MESH, None, v(-10020, 470, 431), r(0, 180, 0), v(0.24, 0.24, 0.24), "DispatchStation/Dormitory", True)

    # Alternatif Merdiven Rampasi (diregi kullanmak istemeyen oyuncu icin sag duvar kenarindan garaja inis)
    spawn_mesh("Station_StairRamp", CUBE, MAT_STEEL, v(-9640, 380, 210), r(-28, 0, 0), v(8.2, 1.6, 0.18), "DispatchStation", True)

    # Itfaiye Istasyonu Inis Diregi / Borusu (FireStationPole) — her senaryoda aktif!
    pole_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireStationPole")
    if pole_cls:
        pole = actor_sub.spawn_actor_from_class(pole_cls, v(-9860, -260, 0), r(0, 0, 0))
        if pole:
            pole.set_actor_label("FireStationPole_Main")

    # 3. Uzun engelsiz surus guzergahi yolu (X=-9000 -> end_x) — kaldirimlar takilma yapmasin diye NoCollision!
    cur_x = -8900.0
    idx = 0
    while cur_x <= end_x + 450.0:
        spawn_mesh(f"Route_Road_{idx}", CUBE, road_mat, v(cur_x, 0, -6), r(), v(8.6, 8.0, 0.14), "DispatchRoute", True)
        spawn_mesh(f"Route_CurbL_{idx}", CUBE, curb_mat, v(cur_x, -420, 8), r(), v(8.6, 0.32, 0.16), "DispatchRoute", False)
        spawn_mesh(f"Route_CurbR_{idx}", CUBE, curb_mat, v(cur_x, 420, 8), r(), v(8.6, 0.32, 0.16), "DispatchRoute", False)
        # Orta kesikli yol cizgisi
        spawn_mesh(f"Route_Dash_{idx}", CUBE, MAT_WHITE, v(cur_x, 0, 2), r(), v(3.2, 0.18, 0.02), "DispatchRoute", False)
        if idx % 2 == 0:
            spawn_mesh(f"Route_LampPost_{idx}", CYL, MAT_STEEL, v(cur_x, -520, 220), r(), v(0.12, 0.12, 4.4), "DispatchRoute", False)
            spawn_point_light(f"Route_LampLight_{idx}", v(cur_x, -440, 410), c(1.0, 0.85, 0.55), 65.0, 900.0, "DispatchRoute")
        cur_x += 800.0
        idx += 1

    # Yesil yonlendirme oklari (NavigationArrow) — guzergah boyunca net rehber
    arrow_cls = unreal.load_class(None, "/Script/Simulasyon_game.NavigationArrow")
    if arrow_cls:
        ax = -8400.0
        ai = 0
        while ax < end_x + 200.0:
            a = actor_sub.spawn_actor_from_class(arrow_cls, v(ax, 0, 145), r(0, 0, 0))
            if a:
                a.set_actor_label(f"NavArrow_Route_{ai}")
            ax += 1200.0
            ai += 1

    # Oyuncu baslangici (istasyon ust katinda, diregin hemen yaninda) + Garajda Gercekci Itfaiye Araci
    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, v(-10000, -260, 490), r(0, 0, 0))
    if ps:
        ps.set_actor_label("Station_PlayerStart")

    truck_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireTruckVehicle")
    if truck_cls:
        t = actor_sub.spawn_actor_from_class(truck_cls, v(-9520, 0, 102), r(0, 0, 0))
        if t:
            t.set_actor_label("FireTruck_Engine1")
            return t
    return None


def new_clean_level(pkg_path):
    if asset_lib.does_asset_exist(pkg_path):
        asset_lib.delete_asset(pkg_path)
    level_sub.new_level(pkg_path)


def save_level():
    return unreal.EditorLoadingAndSavingUtils.save_current_level()


def build_main_menu(hydrant_mesh):
    pkg = f"{LEVELS_DIR}/Lvl_MainMenu"
    unreal.log_warning(f"=== BUILDING {pkg} ===")
    new_clean_level(pkg)

    setup_base_lighting(-14.0, 35.0, 0.45, c(1.0, 0.62, 0.36), 0.28, 0.012, c(0.06, 0.08, 0.14))
    spawn_mesh("Menu_Plaza_Asphalt", CUBE, MAT_DARK, v(0, 0, -10), r(), v(60.0, 60.0, 0.2), "MenuScene", True)
    spawn_mesh("Menu_Station_Backdrop", CUBE, MAT_WHITE, v(750, 0, 320), r(), v(0.6, 28.0, 6.5), "MenuScene", True)
    spawn_mesh("Menu_Station_Stripe", CUBE, MAT_FIRERED, v(715, 0, 520), r(), v(0.2, 28.0, 0.7), "MenuScene", False)
    spawn_mesh("Menu_Hydrant", hydrant_mesh or "/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body", None if hydrant_mesh else MAT_FIRERED, v(250, -340, 0), r(), v(1.5, 1.5, 1.5), "MenuScene", True)

    truck_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireTruckVehicle")
    if truck_cls:
        t = actor_sub.spawn_actor_from_class(truck_cls, v(180, 180, 145), r(0, -145, 0))
        if t:
            t.set_actor_label("FireTruck_Engine1")

    spawn_point_light("Menu_KeyOrange", v(-200, 380, 260), c(1.0, 0.48, 0.16), 95.0, 1400.0, "MenuScene")
    spawn_point_light("Menu_RimBlue", v(420, -240, 320), c(0.18, 0.52, 1.0), 75.0, 1400.0, "MenuScene")

    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, v(-420, -90, 155), r(0, 22, 0))
    if ps:
        ps.set_actor_label("Menu_PlayerStart")
    unreal.log_warning(f"SAVED {pkg}: {save_level()}")


def build_forest_wildfire(fir_mesh, log_mesh, rock_mesh):
    pkg = f"{LEVELS_DIR}/Lvl_ForestWildfire"
    unreal.log_warning(f"=== BUILDING {pkg} (Station + Forest Route + CC0 Pine Forest) ===")
    new_clean_level(pkg)

    setup_base_lighting(-18.0, 40.0, 0.90, c(1.0, 0.66, 0.38), 0.32, 0.008, c(0.14, 0.08, 0.04))
    spawn_mesh("Forest_Ground", CUBE, MAT_WOOD, v(-4200, 0, -20), r(), v(180.0, 100.0, 0.4), "Forest/Terrain", True)
    spawn_mesh("Forest_MountainRidge", CUBE, MAT_GREEN, v(2600, 200, 360), r(-16, 0, 0), v(34.0, 85.0, 6.2), "Forest/Terrain", True)

    build_fire_station_and_route(MAT_DARK, MAT_WOOD, end_x=-1100.0)

    # Orman deresi (Su ikmali)
    spawn_mesh("Forest_Creek", CUBE, MAT_CHROME, v(-650, -850, 3), r(0, 10, 0), v(18.0, 3.2, 0.06), "Forest/Water", False)
    spawn_point_light("Forest_CreekGlow", v(-650, -850, 110), c(0.2, 0.75, 1.0), 35.0, 600.0, "Forest/Water")

    # Gur Yesil Cam Agaclari — hem tum surus guzergahi kenarinda hem orman yangini vadisinde!
    tree_pts = [
        # Guzergah kenari orman koridoru (X=-8600..-1400)
        (-8600, -780), (-7800, -820), (-7000, -760), (-6200, -840), (-5400, -780), (-4600, -820), (-3800, -760), (-3000, -820), (-2200, -760), (-1500, -780),
        (-8400, 780), (-7600, 820), (-6800, 760), (-6000, 840), (-5200, 780), (-4400, 820), (-3600, 760), (-2800, 820), (-2000, 760), (-1400, 780),
        # Orman yangini bolgesi ve cevre tepeler
        (-900, 750), (-450, 820), (0, 780), (420, 820), (850, 680), (1250, 420),
        (1320, -240), (1100, -680), (720, -820), (320, -740), (-150, -980),
        (560, 320), (920, 160), (980, -220), (620, -360), (220, 460), (1580, 520), (1620, -480),
        (-350, 520), (120, -560), (1450, 80), (1280, -520), (-750, 1150), (350, 1150), (850, -1100),
    ]
    for i, (tx, ty) in enumerate(tree_pts):
        sc = 1.05 + (i % 4) * 0.22
        # Gercekci govde + 2 katmanli gur yesil cam taci (asla ciplak cubuk kalmaz!)
        spawn_mesh(f"Pine_Trunk_{i}", CYL, MAT_WOOD, v(tx, ty, 130 * sc), r(), v(0.42 * sc, 0.42 * sc, 2.7 * sc), "Forest/Trees", True)
        c1 = spawn_mesh(f"Pine_CrownLow_{i}", CONE, MAT_GREEN, v(tx, ty, 280 * sc), r(), v(2.5 * sc, 2.5 * sc, 2.4 * sc), "Forest/Trees", False)
        c2 = spawn_mesh(f"Pine_CrownTop_{i}", CONE, MAT_GREEN, v(tx, ty, 430 * sc), r(), v(1.8 * sc, 1.8 * sc, 2.1 * sc), "Forest/Trees", False)
        if c1: c1.static_mesh_component.set_cast_shadow(False)
        if c2: c2.static_mesh_component.set_cast_shadow(False)

    # Devrilmis kutukler & kayalar (CC0) — yoldan ve yangin vadisi girisinden UZAKTA, gecisi ASLA engellemez!
    if log_mesh:
        spawn_mesh("CC0_DeadLog_1", log_mesh, None, v(320, -820, 10), r(0, 35, 0), v(1.1, 1.1, 1.1), "Forest/Details", False)
        spawn_mesh("CC0_DeadLog_2", log_mesh, None, v(820, 760, 10), r(0, -50, 0), v(1.1, 1.1, 1.1), "Forest/Details", False)
    if rock_mesh:
        for i, (rx, ry) in enumerate([(-650, -1350), (350, -1350), (1450, 950), (1650, -950)]):
            spawn_mesh(f"CC0_Rock_{i}", rock_mesh, None, v(rx, ry, 0), r(0, i * 70, 0), v(0.65, 0.65, 0.65), "Forest/Details", False)

    # Kamp alani
    spawn_mesh("Forest_Tent1", CONE, MAT_YELLOW, v(720, 120, 85), r(), v(1.9, 1.9, 1.7), "Forest/Camp", True)
    spawn_mesh("Forest_Tent2", CONE, MAT_RED, v(820, -120, 85), r(), v(1.8, 1.8, 1.6), "Forest/Camp", True)

    evac_cls = unreal.load_class(None, "/Script/Simulasyon_game.EvacuationZone")
    if evac_cls:
        e = actor_sub.spawn_actor_from_class(evac_cls, v(-1020, 380, 5), r())
        if e: e.set_actor_label("EvacuationZone_Forest")

    wind_cls = unreal.load_class(None, "/Script/Simulasyon_game.WildfireWindController")
    if wind_cls:
        actor_sub.spawn_actor_from_class(wind_cls, v(0, 0, 0), r())

    fire_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireActor")
    if fire_cls:
        for flbl, fxyz in [("Fire_Forest_1", (160, -180, 20)), ("Fire_Forest_2", (280, 260, 20)), ("Fire_Forest_3", (680, -320, 20)), ("Fire_Forest_4", (860, 240, 20)), ("Fire_Forest_5", (520, 80, 20))]:
            fa = actor_sub.spawn_actor_from_class(fire_cls, v(*fxyz), r())
            if fa: fa.set_actor_label(flbl)

    vic_cls = unreal.load_class(None, "/Script/Simulasyon_game.CivilianVictim")
    if vic_cls:
        actor_sub.spawn_actor_from_class(vic_cls, v(700, 20, 95), r(0, 180, 0))
        actor_sub.spawn_actor_from_class(vic_cls, v(920, -60, 95), r(0, 160, 0))

    # Orman Hayvanlari (dogrudan haritada yerlesik — yuruyus/kosma animasyonlariyla!)
    animal_cls = unreal.load_class(None, "/Script/Simulasyon_game.ForestAnimalActor")
    if animal_cls:
        animal_spawns = [
            ("ForestAnimal_Deer_1", unreal.ForestAnimalSpecies.DEER, (-820, -240, 0)),
            ("ForestAnimal_Deer_2", unreal.ForestAnimalSpecies.DEER, (380, -420, 0)),
            ("ForestAnimal_Fox_1", unreal.ForestAnimalSpecies.FOX, (-520, 260, 0)),
            ("ForestAnimal_Fox_2", unreal.ForestAnimalSpecies.FOX, (240, -150, 0)),
            ("ForestAnimal_Rabbit_1", unreal.ForestAnimalSpecies.RABBIT, (-680, 120, 0)),
            ("ForestAnimal_Rabbit_2", unreal.ForestAnimalSpecies.RABBIT, (-260, -260, 0)),
            ("ForestAnimal_Bird_1", unreal.ForestAnimalSpecies.BIRD, (-450, -80, 0)),
            ("ForestAnimal_Bird_2", unreal.ForestAnimalSpecies.BIRD, (120, 180, 0)),
        ]
        for albl, sp, axyz in animal_spawns:
            an = actor_sub.spawn_actor_from_class(animal_cls, v(*axyz), r(0, 0, 0))
            if an:
                an.set_actor_label(albl)
                an.set_folder_path("Forest/Animals")
                an.set_editor_property("species", sp)

    unreal.log_warning(f"SAVED {pkg}: {save_level()}")


def build_cat_rescue(big_tree_mesh, hydrant_mesh):
    pkg = f"{LEVELS_DIR}/Lvl_CatRescue"
    unreal.log_warning(f"=== BUILDING {pkg} (Station + Neighborhood Route + Truck Ladder + Real 3D Cat) ===")
    new_clean_level(pkg)

    setup_base_lighting(-38.0, -45.0, 1.35, c(1.0, 0.94, 0.84), 0.38, 0.002, c(0.42, 0.60, 0.88))
    spawn_mesh("Suburb_Ground", CUBE, MAT_GREEN, v(-4200, 0, -16), r(), v(180.0, 90.0, 0.3), "Suburb/Ground", True)

    build_fire_station_and_route(MAT_DARK, MAT_WHITE, end_x=-650.0)

    # Mahalle evleri & bahce agaclari (uzun guzergah boyunca!)
    for hx, hy in [(-7800, -820), (-6400, -820), (-5000, -820), (-3600, -820), (-2200, -820), (-1200, -820),
                   (-7800, 820), (-6400, 820), (-5000, 820), (-3600, 820), (-2200, 820), (-1200, 820),
                   (980, -520), (980, 620)]:
        spawn_mesh(f"House_Body_{hx}_{hy}", CUBE, MAT_WHITE, v(hx, hy, 210), r(), v(8.0, 7.6, 4.2), "Suburb/Houses", True)
        spawn_mesh(f"House_Roof_{hx}_{hy}", CONE, MAT_RED if hy < 0 else MAT_FIRERED, v(hx, hy, 540), r(0, 45, 0), v(11.0, 11.0, 2.5), "Suburb/Houses", False)

    spawn_mesh("Suburb_Hydrant", hydrant_mesh or "/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body", None if hydrant_mesh else MAT_FIRERED, v(-580, -380, 0), r(), v(1.5, 1.5, 1.5), "Suburb/Props", True)

    # DEV CINAR AGACI (Poly Haven CC0 island_tree_01 + guclu dal)
    if big_tree_mesh:
        spawn_mesh("CC0_HeroTree", big_tree_mesh, None, v(320, 0, 0), r(), v(1.85, 1.85, 1.85), "Suburb/HeroTree", True)
    else:
        spawn_mesh("HeroTree_Trunk", CYL, MAT_WOOD, v(360, 0, 240), r(), v(1.15, 1.15, 4.8), "Suburb/HeroTree", True)
        spawn_mesh("HeroTree_Canopy", SPH, MAT_GREEN, v(360, 0, 620), r(), v(6.2, 6.2, 4.4), "Suburb/HeroTree", False)
    spawn_mesh("HeroTree_CatBranch", CYL, MAT_WOOD, v(210, 0, 435), r(78, 0, 0), v(0.28, 0.28, 2.4), "Suburb/HeroTree", False)

    # Kedi sahibinin bekledigi bahce alani (yesil isikli teslim noktasi)
    spawn_mesh("Owner_DeliveryZone", CYL, MAT_YELLOW, v(-220, 360, 4), r(), v(1.7, 1.7, 0.06), "Suburb/Owner", False)
    spawn_point_light("Owner_Light", v(-220, 360, 140), c(0.2, 1.0, 0.5), 35.0, 480.0, "Suburb/Owner")

    # Arac ustu Teleskopik Merdiven (BeginPlay/Tick'te FireTruck_Engine1 tavanina otomatik baglanir!)
    ladder_cls = unreal.load_class(None, "/Script/Simulasyon_game.TelescopicLadderActor")
    if ladder_cls:
        lad = actor_sub.spawn_actor_from_class(ladder_cls, v(-9520, 0, 310), r(0, 0, 0))
        if lad: lad.set_actor_label("TruckMounted_TelescopicLadder")

    # Gercek 3D Kedi (dalin uzerinde Z=465!)
    cat_cls = unreal.load_class(None, "/Script/Simulasyon_game.RescueCatActor")
    if cat_cls:
        cat = actor_sub.spawn_actor_from_class(cat_cls, v(190, 0, 458), r(0, 180, 0))
        if cat:
            cat.set_actor_label("RescueCat_Hero")
            try:
                cat.set_editor_property("owner_delivery_location", v(-220, 360, 40))
            except Exception:
                pass

    unreal.log_warning(f"SAVED {pkg}: {save_level()}")


def build_apartment_fire(hydrant_mesh, barrier_mesh):
    pkg = f"{LEVELS_DIR}/Lvl_ApartmentFire"
    unreal.log_warning(f"=== BUILDING {pkg} (Full OFPA Apartment + No MedKit + CC0 Street) ===")
    if asset_lib.does_asset_exist(pkg):
        asset_lib.delete_asset(pkg)

    world = unreal.EditorLoadingAndSavingUtils.load_map(BASE_APT_LEVEL)
    if not world:
        return

    # Ilk yardim cantasini kaldir, kazazedeleri zemine gomulmeyecek temiz yukseklige sabitle
    for act in actor_sub.get_all_level_actors():
        cls = act.get_class().get_name()
        if cls == "EmergencyMedKitActor":
            actor_sub.destroy_actor(act)
        elif cls == "CivilianVictim":
            loc = act.get_actor_location()
            act.set_actor_location(v(loc.x, loc.y, max(loc.z, 65.0)), False, False)

    spawn_mesh("CC0_Apt_Hydrant", hydrant_mesh or "/Game/FireSimulation/Models/Hydrant_Body.Hydrant_Body", None if hydrant_mesh else MAT_FIRERED, v(-860, 260, 0), r(), v(1.5, 1.5, 1.5), "ScenarioC/Street", True)
    if barrier_mesh:
        spawn_mesh("CC0_Apt_Barrier1", barrier_mesh, None, v(-840, -340, 0), r(0, 90, 0), v(1.2, 1.2, 1.2), "ScenarioC/Street", True)

    unreal.log_warning(f"SAVED {pkg}: {unreal.EditorLoadingAndSavingUtils.save_map(world, pkg)}")


def build_traffic_accident(barrier_mesh):
    pkg = f"{LEVELS_DIR}/Lvl_TrafficAccident"
    unreal.log_warning(f"=== BUILDING {pkg} (Station + Highway Route + CC0 Barriers + Trapped Car) ===")
    new_clean_level(pkg)

    setup_base_lighting(-12.0, 20.0, 0.25, c(0.55, 0.68, 1.0), 0.22, 0.008, c(0.04, 0.06, 0.10))
    spawn_mesh("Highway_Asphalt", CUBE, MAT_DARK, v(-4400, 0, -10), r(), v(180.0, 18.0, 0.2), "Highway/Road", True)

    build_fire_station_and_route(MAT_DARK, MAT_WHITE, end_x=-900.0)

    for lx in range(-8600, 1400, 800):
        spawn_mesh(f"Highway_LampPost_{lx}", CYL, MAT_STEEL, v(lx, 840, 280), r(), v(0.16, 0.16, 5.6), "Highway/Lights", True)
        spawn_point_light(f"Highway_LampLight_{lx}", v(lx, 740, 520), c(1.0, 0.78, 0.45), 90.0, 1050.0, "Highway/Lights")
        if barrier_mesh:
            spawn_mesh(f"CC0_BarrierN_{lx}", barrier_mesh, None, v(lx, 780, 0), r(), v(1.4, 1.4, 1.4), "Highway/Barriers", True)
            spawn_mesh(f"CC0_BarrierS_{lx}", barrier_mesh, None, v(lx, -780, 0), r(), v(1.4, 1.4, 1.4), "Highway/Barriers", True)

    spawn_mesh("Accident_Car2", "/Game/FireSimulation/Environment/FBX/body.body", MAT_RED, v(480, 220, 12), r(0, -125, 0), v(0.9, 0.9, 0.9), "Highway/Vehicles", True)

    evac_cls = unreal.load_class(None, "/Script/Simulasyon_game.EvacuationZone")
    if evac_cls:
        actor_sub.spawn_actor_from_class(evac_cls, v(-680, 420, 5), r())

    trapped_cls = unreal.load_class(None, "/Script/Simulasyon_game.TrappedVehicleActor")
    if trapped_cls:
        actor_sub.spawn_actor_from_class(trapped_cls, v(160, -80, 12), r(0, 25, 0))

    fire_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireActor")
    if fire_cls:
        for flbl, fxyz in [("Fire_Car1_Engine", (260, -30, 35)), ("Fire_Car2_Fuel", (450, 210, 30)), ("Fire_Asphalt_Spill", (310, 110, 15))]:
            fa = actor_sub.spawn_actor_from_class(fire_cls, v(*fxyz), r())
            if fa: fa.set_actor_label(flbl)

    vic_cls = unreal.load_class(None, "/Script/Simulasyon_game.CivilianVictim")
    if vic_cls:
        actor_sub.spawn_actor_from_class(vic_cls, v(120, -190, 40), r(0, 90, 0))

    unreal.log_warning(f"SAVED {pkg}: {save_level()}")


def build_chemical_factory(barrel_mesh, lamp_mesh):
    pkg = f"{LEVELS_DIR}/Lvl_ChemicalFactory"
    unreal.log_warning(f"=== BUILDING {pkg} (Station + Industrial Route + CC0 Barrels & Lamps) ===")
    new_clean_level(pkg)

    setup_base_lighting(-22.0, 55.0, 0.68, c(1.0, 0.76, 0.48), 0.28, 0.011, c(0.10, 0.09, 0.04))
    spawn_mesh("Factory_Floor", CUBE, MAT_DARK, v(-4400, 0, -15), r(), v(180.0, 44.0, 0.3), "Factory/Structure", True)

    build_fire_station_and_route(MAT_DARK, MAT_YELLOW, end_x=-1050.0)

    spawn_mesh("Factory_Wall_East", CUBE, MAT_STEEL, v(1800, 0, 300), r(), v(0.4, 22.0, 6.0), "Factory/Structure", True)
    spawn_mesh("Factory_Wall_North", CUBE, MAT_STEEL, v(600, 1100, 300), r(), v(24.0, 0.4, 6.0), "Factory/Structure", True)
    spawn_mesh("Factory_Wall_South", CUBE, MAT_STEEL, v(600, -1100, 300), r(), v(24.0, 0.4, 6.0), "Factory/Structure", True)
    spawn_mesh("Factory_Wall_WestL", CUBE, MAT_STEEL, v(-600, -680, 300), r(), v(0.4, 8.4, 6.0), "Factory/Structure", True)
    spawn_mesh("Factory_Wall_WestR", CUBE, MAT_STEEL, v(-600, 680, 300), r(), v(0.4, 8.4, 6.0), "Factory/Structure", True)
    spawn_mesh("Factory_Roof", CUBE, MAT_STEEL, v(600, 0, 600), r(), v(24.4, 22.4, 0.3), "Factory/Structure", True)
    spawn_mesh("Factory_GasPipe_Main", CYL, MAT_YELLOW, v(500, 960, 220), r(90, 0, 0), v(0.24, 0.24, 20.0), "Factory/Props", False)

    use_barrel = barrel_mesh or "/Game/FireSimulation/Models/Barrel_Middle.Barrel_Middle"
    barrel_scale = v(1.35, 1.35, 1.35) if barrel_mesh else v(0.95, 0.95, 1.0)
    for i, (bx, by) in enumerate([
        (100, -720), (220, -720), (340, -720), (460, -720),
        (100, 720), (220, 720), (340, 720), (460, 720),
        (1250, -600), (1380, -600), (1250, 600), (1380, 600),
        (820, -450), (820, 450), (1550, -180), (1550, 180),
    ]):
        spawn_mesh(f"CC0_ChemBarrel_{i}", use_barrel, None if barrel_mesh else (MAT_FIRERED if i % 2 == 0 else MAT_YELLOW), v(bx, by, 0), r(0, i * 29, 0), barrel_scale, "Factory/Barrels", True)

    if lamp_mesh:
        spawn_mesh("CC0_FactoryLamp1", lamp_mesh, None, v(150, 0, 560), r(), v(1.8, 1.8, 1.8), "Factory/Lights", False)
        spawn_mesh("CC0_FactoryLamp2", lamp_mesh, None, v(1150, 0, 560), r(), v(1.8, 1.8, 1.8), "Factory/Lights", False)
    spawn_point_light("Factory_Overhead1", v(150, 0, 500), c(1.0, 0.85, 0.55), 115.0, 1300.0, "Factory/Lights")
    spawn_point_light("Factory_Overhead2", v(1150, 0, 500), c(1.0, 0.72, 0.35), 115.0, 1300.0, "Factory/Lights")

    evac_cls = unreal.load_class(None, "/Script/Simulasyon_game.EvacuationZone")
    if evac_cls: actor_sub.spawn_actor_from_class(evac_cls, v(-1020, 420, 5), r())

    elec_cls = unreal.load_class(None, "/Script/Simulasyon_game.ElectricPanelActor")
    if elec_cls: actor_sub.spawn_actor_from_class(elec_cls, v(-560, 290, 140), r())

    gas_cls = unreal.load_class(None, "/Script/Simulasyon_game.GasValveActor")
    if gas_cls: actor_sub.spawn_actor_from_class(gas_cls, v(400, 1020, 120), r(0, -90, 0))

    fire_cls = unreal.load_class(None, "/Script/Simulasyon_game.FireActor")
    if fire_cls:
        for flbl, fxyz in [("Fire_Factory_1", (260, -680, 40)), ("Fire_Factory_2", (260, 680, 40)), ("Fire_Factory_3", (820, -380, 40)), ("Fire_Factory_4", (1320, -560, 40)), ("Fire_Factory_5", (1320, 560, 40))]:
            fa = actor_sub.spawn_actor_from_class(fire_cls, v(*fxyz), r())
            if fa: fa.set_actor_label(flbl)

    vic_cls = unreal.load_class(None, "/Script/Simulasyon_game.CivilianVictim")
    if vic_cls:
        actor_sub.spawn_actor_from_class(vic_cls, v(580, 180, 40), r(0, 180, 0))
        actor_sub.spawn_actor_from_class(vic_cls, v(1420, 0, 40), r(0, 180, 0))

    unreal.log_warning(f"SAVED {pkg}: {save_level()}")


def main():
    if not asset_lib.does_directory_exist(LEVELS_DIR):
        asset_lib.make_directory(LEVELS_DIR)

    import_cc0_assets()

    fir_mesh = find_imported_mesh("fir_tree_01")
    big_tree_mesh = find_imported_mesh("island_tree_01")
    log_mesh = find_imported_mesh("dead_tree_trunk")
    rock_mesh = find_imported_mesh("coast_rocks_01")
    barrier_mesh = find_imported_mesh("concrete_road_barrier")
    barrel_mesh = find_imported_mesh("Barrel_01")
    hydrant_mesh = find_imported_mesh("fire_hydrant")
    lamp_mesh = find_imported_mesh("hanging_industrial_lamp")

    unreal.log_warning(f"RESOLVED CC0 MESHES: fir={fir_mesh}, bigTree={big_tree_mesh}, barrier={barrier_mesh}, barrel={barrel_mesh}, hydrant={hydrant_mesh}")

    build_main_menu(hydrant_mesh)
    build_forest_wildfire(fir_mesh, log_mesh, rock_mesh)
    build_cat_rescue(big_tree_mesh, hydrant_mesh)
    build_apartment_fire(hydrant_mesh, barrier_mesh)
    build_traffic_accident(barrier_mesh)
    build_chemical_factory(barrel_mesh, lamp_mesh)
    unreal.log_warning("=== ALL 6 UPGRADED WORLDS BUILT & SAVED SUCCESSFULLY ===")


if __name__ == "__main__":
    main()
