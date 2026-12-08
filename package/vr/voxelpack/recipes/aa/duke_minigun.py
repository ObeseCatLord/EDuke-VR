"""Alien Armageddon Duke minigun (the upgraded chaingun; HUD 10367-10372, pickup 8958).

A black four-barrel rotary gun: the barrel cluster in a ribbed collar, two blocky housings, the side handle
the off hand holds, the hooked rear handle with its red thumb button for the trigger hand, and the green LCD
ammo counter on top of the rear housing that the HUD frames show from behind.
The body is AA's own pickup voxel (8958_chaingun_upgrade) at its native size, which already is Voxel Duke
density. Added with kit primitives: the raised LCD housing with its lit screen (AA's voxel only has
an empty frame there);
the red thumb button is lit. Nothing from Voxel Duke, no original part files.
"""

AAVOX = '8958_chaingun_upgrade'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace



def build(m):
    m.aa('8958_chaingun_upgrade', at=(0, -11, 0))
    # the LCD counter on the rear housing (HUD 10367): dark bezel, lit green screen with two digit shadows
    m.material('lcd', [104, 108, 112, 116, 120, 122, 124])
    m.box((51, 62), (-4, 4), (5, 5), 'black')
    m.box((52, 61), (-3, 3), (4, 4), 'black')
    m.decal('top', (52, -3), ['kkkkkkkkkk',
                              'kgGgGGgGGk',
                              'kGgdGgdGgk',
                              'kGGdGGdGGk',
                              'kGgdGgdGgk',
                              'kgGGgGGgGk',
                              'kkkkkkkkkk'],
            {'k': ['gunmetal', 2], 'g': ['lcd', 4], 'G': ['lcd', 5], 'd': ['lcd', 2]})
    m.glow_material('lcd')
    m.glow((75, 78), (-4, 4), (3, 6))            # the red thumb button on the rear handle
    m.mark('grip', x=(79, 88), y=(-4, 4), z=(3, 14))
    m.mark('muzzle', x=(0, 3), y=(-5, 5), z=(9, 20))
    m.mark('support', x=(28, 35), y=(6, 16), z=(15, 20))
    m.option(flash_colours=((255, 240, 180), (250, 150, 40)))
