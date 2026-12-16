import unreal

world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/ThirdPerson/Lvl_ThirdPerson")
actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
all_actors = actor_subsystem.get_all_level_actors()

labels = [a.get_actor_label() for a in all_actors]
classes = [a.get_class().get_name() for a in all_actors]

unreal.log_warning(f"=== LEVEL VERIFICATION SUMMARY (Total: {len(all_actors)} actors) ===")
key_checks = [
    "FireTruck_Engine1", "FireStationPole", "NavArrow_Guide_0", "NavArrow_Guide_1", "NavArrow_Guide_2",
    "Station_Bed1", "CivilianVictim_Bedroom", "CivilianVictim_LivingRoom",
    "ElectricPanel_Foyer", "GasValve_Kitchen", "EmergencyMedKit_LivingRoom",
    "FireActor_Kitchen_Stove", "EvacuationZone_Ambulance"
]

for item in key_checks:
    found = item in labels
    unreal.log_warning(f" - {item}: {'FOUND (OK)' if found else 'MISSING (ERROR)'}")

for a in all_actors:
    if a.get_class().get_name() == "PlayerStart":
        loc = a.get_actor_location()
        unreal.log_warning(f" - PlayerStart Location: X={loc.x}, Y={loc.y}, Z={loc.z}")

unreal.log_warning("=== VERIFICATION COMPLETE ===")
