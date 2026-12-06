"""Alien Armageddon Chronolator (family chronolator; HUD 22246 / 22247, pickup 22245).

Deanova's time rifle: the barrel is a shaft of dark drums inside an open blue cage (light-blue rails and cross
bars on top, windowed side walls), and four square orange frames stand round the cage, leaning back, as the HUD
frames show them from behind. Behind it an orange receiver with a faceted ribbed roof and the blue rail running
on along both flanks, a lower frame with a slung bar under the fore-end, a black ribbed raked magazine, and a
raked grip closed into a skeleton stock by a strut from the butt (the pickup's side view). All original parts
(parts/chronolator_*.vox, drawn by parts/src/chronolator.py); nothing from Voxel Duke or AA's voxels.
"""


def build(m):
    m.part('chronolator_frames')
    m.part('chronolator_cage')
    m.part('chronolator_receiver')
    m.part('chronolator_frame')
    m.part('chronolator_stock')
    m.mark('grip', x=(65, 74), y=(-2, 2), z=(15, 25))
    m.mark('trigger', x=(61, 62), z=(16, 18))
    m.mark('muzzle', x=(0, 2), y=(-4, 4), z=(1, 8))
    m.mark('support', x=(22, 38), z=(9, 15))
    m.option(flash_colours=((215, 230, 255), (70, 110, 255)))
