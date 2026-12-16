"""Sam's red sneaker, pale toe cap and denim cuff. TC kick frames 7416–7428."""
def build(m):
    for z, colour in ((-2, 'cream'), (-1, 'cream'), (0, 'rubber')):
        m.box((7,33),(-6,6),(z,z),colour)
        for x in (7,33):
            m.cyl('z',(x,0),6.7,(z,z),colour)
    for x in range(4,37,3):
        m.paint((x,x),(-7,7),(0,0),'black')
    m.ellipsoid((8,0,-6),(8,6.5,4.8),'cream')
    for x in range(11,36):
        top = -10-min(8,(x-11)//2)
        m.box((x,x),(-6,6),(top+1,-3),'red')
        m.box((x,x),(-5,5),(top,-3),'red')
        m.paint((x,x),(-6,6),(-5,-5),'darkred')
        if x in (13,16,19,22,25):
            m.box((x,x),(-4,4),(top-1,top),'darkred')
            for y in (-4,4):
                m.box((x,x),(y,y),(top-1,top-1),'steel')
    m.cyl('z',(33,0),6.1,(-18,-3),'red')
    m.cyl('z',(31,0),6.2,(-23,-18),'cream')
    m.cyl('z',(31,0),7.9,(-46,-21),'navy')
    for z in (-22,-25,-34,-41):
        m.cyl('z',(31,0),8.4,(z,z+1),'blue',shade=2)
