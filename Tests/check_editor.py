"""Unreal Python commandlet smoke test. Never save the map."""
from pathlib import Path
import unreal as ue


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
actor = actors.spawn_actor_from_class(ue.HemicycleGeneratorActor, ue.Vector(), ue.Rotator(), True)
try:
    get = actor.get_editor_property
    put = actor.set_editor_property
    put("auto_generate_in_construction_script", False)
    cube = ue.load_asset("/Engine/BasicShapes/Cube")
    check(cube is not None, "Engine test mesh missing")
    put("seat_mesh", cube)
    counts = [26, 29, 32, 35, 38, 41, 44, 47, 50, 53]
    for mode in ("INNER_TO_OUTER", "OUTER_TO_INNER", "ANGULAR_LEGACY"):
        put("distribution", getattr(ue.HemicycleOrder, mode))
        for reverse in (False, True):
            put("reverse_seats", reverse)
            actor.generate_hemicycle()
            seats = get("generated_seats")
            check(len(seats) == 395, "seat count")
            actual = [(s.row_index, s.seat_index_in_row) for s in seats]
            check(len(set(actual)) == 395, "unique coordinates")
            if mode != "ANGULAR_LEGACY":
                rows = range(10) if mode == "INNER_TO_OUTER" else reversed(range(10))
                expected = [(i, counts[i] - j - 1 if reverse else j)
                            for i in rows for j in range(counts[i])]
                check(actual == expected, mode)
            elif not reverse:
                legacy = actual
            else:
                check(actual == legacy[::-1], "reversed angular order")
            check(all(s.global_index == i for i, s in enumerate(seats)), "indices")
            check(all(s.mesh_component.get_editor_property("static_mesh") == cube for s in seats), "mesh")
    source = Path(__file__).resolve().parents[1] / "Examples" / "groups.csv"
    put("groups_file", ue.FilePath(file_path=str(source)))
    actor.reload_groups_file()
    check(get("import_status") == "OK: 395", str(get("import_status")))
    check(actor.apply_groups_csv('Group,Seats\n"Équipe, A",0\nB,1\nC,394'), "valid CSV")
    seats = get("generated_seats")
    check([s.group_index for s in seats[:2]] == [1, 2], "group boundary")
    before = actor.get_generated_seat_mesh(0)
    for invalid in ("", "X,Y\nA,395", "Group;Seats\nA;394", "Group,Seats\nA,396",
                    "Group,Seats\nA,100\na,295", "Group,Seats\nA,-1", "Group,Seats\nA,3.5"):
        check(not actor.apply_groups_csv(invalid), invalid)
        check(actor.get_generated_seat_mesh(0) == before, "invalid input changed layout")
    actor.clear_hemicycle()
    check(not get("generated_seats") and not get("generated_seat_count"), "clear")
    ue.log("HEMICYCLE_CHECK_OK")
finally:
    actors.destroy_actor(actor)
