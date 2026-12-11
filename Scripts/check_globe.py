import unreal as ue
mesh=ue.load_asset("/Game/ImpulsAI/Earth/Globe.Globe")
material=ue.load_asset("/Game/ImpulsAI/Earth/MI_EC_Globe8_Dark.MI_EC_Globe8_Dark")
assert mesh and material
ue.log("IMPULS_GLOBE_BOUNDS "+str(mesh.get_bounding_box()))
