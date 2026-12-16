import unreal

mat_folder = "/Game/FireSimulation/Vehicle/"

colors = {
    "Boya_Kirmizi": (unreal.LinearColor(0.85, 0.03, 0.03, 1.0), 0.1, 0.3, unreal.LinearColor(0,0,0,0)), # Vibrant fire red
    "Beyaz_Serit": (unreal.LinearColor(0.95, 0.95, 0.95, 1.0), 0.0, 0.4, unreal.LinearColor(0,0,0,0)),
    "Reflektif_Serit": (unreal.LinearColor(0.98, 0.95, 0.4, 1.0), 0.0, 0.3, unreal.LinearColor(0.5, 0.45, 0.1, 1.0)), # Neon reflective yellow
    "Aluminyum": (unreal.LinearColor(0.82, 0.85, 0.88, 1.0), 0.85, 0.25, unreal.LinearColor(0,0,0,0)),
    "Krom": (unreal.LinearColor(0.92, 0.94, 0.98, 1.0), 0.95, 0.1, unreal.LinearColor(0,0,0,0)),
    "Elmas_Sac": (unreal.LinearColor(0.75, 0.78, 0.82, 1.0), 0.85, 0.35, unreal.LinearColor(0,0,0,0)),
    "Paslanmaz": (unreal.LinearColor(0.78, 0.80, 0.84, 1.0), 0.8, 0.3, unreal.LinearColor(0,0,0,0)),
    "Kepenk": (unreal.LinearColor(0.72, 0.75, 0.78, 1.0), 0.8, 0.35, unreal.LinearColor(0,0,0,0)),
    "Sasi_Metal": (unreal.LinearColor(0.04, 0.04, 0.045, 1.0), 0.6, 0.6, unreal.LinearColor(0,0,0,0)),
    "Siyah_Plastik": (unreal.LinearColor(0.02, 0.02, 0.025, 1.0), 0.0, 0.7, unreal.LinearColor(0,0,0,0)),
    "Lastik": (unreal.LinearColor(0.035, 0.035, 0.038, 1.0), 0.0, 0.85, unreal.LinearColor(0,0,0,0)),
    "Jant": (unreal.LinearColor(0.85, 0.86, 0.88, 1.0), 0.85, 0.25, unreal.LinearColor(0,0,0,0)),
    "Cam": (unreal.LinearColor(0.02, 0.04, 0.06, 1.0), 0.2, 0.1, unreal.LinearColor(0,0,0,0)),
    "Far": (unreal.LinearColor(1.0, 0.95, 0.85, 1.0), 0.0, 0.1, unreal.LinearColor(3.0, 2.8, 2.4, 1.0)), # Glowing headlight
    "Stop": (unreal.LinearColor(0.9, 0.02, 0.02, 1.0), 0.0, 0.2, unreal.LinearColor(2.5, 0.05, 0.05, 1.0)), # Glowing brake light
    "Sinyal": (unreal.LinearColor(1.0, 0.45, 0.02, 1.0), 0.0, 0.2, unreal.LinearColor(2.0, 0.8, 0.05, 1.0)),
    "Tepe_Kirmizi": (unreal.LinearColor(1.0, 0.02, 0.02, 1.0), 0.0, 0.1, unreal.LinearColor(4.0, 0.05, 0.05, 1.0)), # Siren red
    "Tepe_Mavi": (unreal.LinearColor(0.05, 0.2, 1.0, 1.0), 0.0, 0.1, unreal.LinearColor(0.2, 0.8, 4.0, 1.0)), # Siren blue
    "Yangin_Hortumu": (unreal.LinearColor(0.92, 0.75, 0.15, 1.0), 0.0, 0.6, unreal.LinearColor(0,0,0,0)), # Canvas yellow hose
    "Emme_Hortumu": (unreal.LinearColor(0.06, 0.06, 0.07, 1.0), 0.2, 0.7, unreal.LinearColor(0,0,0,0)),
    "Kirmizi_Yazi": (unreal.LinearColor(0.8, 0.02, 0.02, 1.0), 0.0, 0.4, unreal.LinearColor(0,0,0,0)),
    "Gosterge": (unreal.LinearColor(0.9, 0.9, 0.88, 1.0), 0.0, 0.4, unreal.LinearColor(0.2, 0.2, 0.2, 1.0)),
}

for name, (base_col, metallic, roughness, emissive) in colors.items():
    asset_path = mat_folder + name + "." + name
    mat = unreal.EditorAssetLibrary.load_asset(asset_path)
    if mat and isinstance(mat, unreal.Material):
        # We can create a simple expression or modify if material has expressions
        pass

unreal.log_warning("Truck material colors defined.")
